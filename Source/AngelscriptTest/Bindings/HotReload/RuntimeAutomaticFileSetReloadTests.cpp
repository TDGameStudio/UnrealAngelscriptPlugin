#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Bindings/Support/RuntimeAutomaticStartupProbe.h"
#include "Core/AngelscriptRuntimeModule.h"
#include "Core/AngelscriptSubsystem.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

namespace
{
    constexpr const TCHAR* FileSetSection = TEXT("AngelscriptTest.AutomaticFileSetReload");
    constexpr const TCHAR* AddedClassName = TEXT("UAutomaticFileSetAdded");

    class FAutomaticFileSetReloadCommand final : public IAutomationLatentCommand
    {
    public:
        explicit FAutomaticFileSetReloadCommand(FAutomationTestBase* InTest) : Test(InTest) {}

        bool Update() override
        {
            if (Phase == EPhase::Setup) return Setup();
            if (FPlatformTime::Seconds() > Deadline)
            {
                Test->AddError(FString::Printf(TEXT("Automatic file-set reload timed out: phase=%d sources=%d modules=%d diagnostic=%s"),
                    int32(Phase), Runtime->GetDiscoveredSourceCount(), Runtime->GetPublishedModuleCount(), *Runtime->GetDiagnostic()));
                return true;
            }
            if (!CheckOwner()) return true;

            if (Phase == EPhase::WaitForRejectedAddition && !Runtime->GetDiagnostic().IsEmpty())
            {
                if (!Test->TestNull(TEXT("Rejected addition publishes no candidate class"), Runtime->FindScriptClass(AddedClassName))
                    || !CheckCounts(1) || !CheckControl()) return true;
                Test->AddInfo(TEXT("AutomaticFileSetRejected Sources=1 Modules=1 OriginalValue=1 CandidateVisible=0 SameRuntime=1 SameSDK=1"));
                if (!Write(AddedFile, AddedSource(41))) return true;
                Advance(EPhase::WaitForAddition);
            }
            else if (Phase == EPhase::WaitForAddition && Runtime->FindScriptClass(AddedClassName))
            {
                if (!CheckCounts(2) || !CheckControl() || !CheckAdded(41)
                    || !Test->TestTrue(TEXT("A corrected new file clears its rejected-candidate diagnostic"), Runtime->GetDiagnostic().IsEmpty())) return true;
                Test->AddInfo(TEXT("AutomaticFileSetAdded Sources=2 Modules=2 AddedValue=41 OriginalValue=1 ManualReloadCalls=0"));
                if (!Remove(AddedFile)) return true;
                Advance(EPhase::WaitForRemoval);
            }
            else if (Phase == EPhase::WaitForRemoval && !Runtime->FindScriptClass(AddedClassName))
            {
                if (!CheckCounts(1) || !CheckControl()) return true;
                auto* Context = FAngelscriptEngine::TryGetByScriptEngine(InitialSDK);
                if (!Test->TestNotNull(TEXT("Runtime keeps its borrowed context after removal"), Context)
                    || !Test->TestFalse(TEXT("Deleted file is absent from the active module lookup"), Context->GetModuleByModuleName(TEXT("AddedFileSet")).IsValid())) return true;
                Test->AddInfo(TEXT("AutomaticFileSetRemoved Sources=1 Modules=1 ClassVisible=0 ModuleVisible=0 OriginalValue=1"));
                if (!Write(AddedFile, AddedSource(42))) return true;
                Advance(EPhase::WaitForRecreation);
            }
            else if (Phase == EPhase::WaitForRecreation && Runtime->FindScriptClass(AddedClassName))
            {
                if (!CheckCounts(2) || !CheckControl() || !CheckAdded(42)) return true;
                Test->AddInfo(TEXT("AutomaticFileSetRecreated Sources=2 Modules=2 AddedValue=42 SameRuntime=1 SameSDK=1"));
                Control.Reset();
                if (!Remove(AddedFile) || !Remove(SourceFile)) return true;
                Advance(EPhase::WaitForEmptyRoot);
            }
            else if (Phase == EPhase::WaitForEmptyRoot && Runtime->GetPublishedModuleCount() == 0)
            {
                if (!CheckCounts(0)
                    || !Test->TestNull(TEXT("Removing the last file retires the initial class lookup"), Runtime->FindScriptClass(TEXT("URuntimeWatchedObject")))
                    || !Test->TestNull(TEXT("Removing all files retires the added class lookup"), Runtime->FindScriptClass(AddedClassName))) return true;
                Test->AddInfo(TEXT("AutomaticFileSetEmpty Sources=0 Modules=0 ClassVisible=0 Ready=1 SameRuntime=1 SameSDK=1"));
                if (!Write(SourceFile, InitialSource)) return true;
                Advance(EPhase::WaitForRestoration);
            }
            else if (Phase == EPhase::WaitForRestoration && Runtime->FindScriptClass(TEXT("URuntimeWatchedObject")))
            {
                if (!CheckCounts(1) || !CreateControl() || !CheckControl()
                    || !Test->TestTrue(TEXT("Restored source has no reload diagnostic"), Runtime->GetDiagnostic().IsEmpty())) return true;
                Test->AddInfo(TEXT("AutomaticFileSetRestored Sources=1 Modules=1 OriginalValue=1 Creates=1 Releases=0 Legacy=0"));
                return true;
            }
            return false;
        }

    private:
        enum class EPhase { Setup, WaitForRejectedAddition, WaitForAddition, WaitForRemoval, WaitForRecreation, WaitForEmptyRoot, WaitForRestoration };
        FAutomationTestBase* Test;
        EPhase Phase = EPhase::Setup;
        FAngelscriptEngine* Runtime = nullptr;
        asIScriptEngine* InitialSDK = nullptr;
        TStrongObjectPtr<UObject> Control;
        FString SourceFile;
        FString AddedFile;
        FString InitialSource;
        double Deadline = 0;

        void Advance(EPhase Next) { Phase = Next; Deadline = FPlatformTime::Seconds() + 12.0; }
        static FString AddedSource(int32 Value)
        {
            return FString::Printf(TEXT("class UAutomaticFileSetAdded : UObject { UFUNCTION() int GetValue() { return %d; } }\n"), Value);
        }
        bool Write(const FString& Path, const FString& Source)
        {
            return Test->TestTrue(TEXT("Write the real source file in the configured watched root"), FFileHelper::SaveStringToFile(Source, *Path));
        }
        bool Remove(const FString& Path)
        {
            return Test->TestTrue(TEXT("Delete the real source file in the configured watched root"), IFileManager::Get().Delete(*Path));
        }
        bool CheckOwner()
        {
            return Test->TestTrue(TEXT("Automatic file changes keep the module Runtime"), UAngelscriptSubsystem::GetPrimaryEngine() == Runtime)
                && Test->TestTrue(TEXT("Automatic file changes keep Runtime ready"), Runtime->IsReady())
                && Test->TestTrue(TEXT("Automatic file changes keep its SDK"), Runtime->GetScriptEngine() == InitialSDK)
                && Test->TestEqual(TEXT("File changes do not create another SDK"), Runtime->GetNativeEngineCreateCount(), uint32(1))
                && Test->TestEqual(TEXT("File changes do not release the active SDK"), Runtime->GetNativeEngineReleaseCount(), uint32(0))
                && Test->TestFalse(TEXT("Legacy Runtime stays dormant during file-set reload"), FAngelscriptEngine::IsInitialized());
        }
        bool CheckCounts(int32 Count)
        {
            return Test->TestEqual(TEXT("Published source set matches disk"), Runtime->GetDiscoveredSourceCount(), Count)
                && Test->TestEqual(TEXT("Active module set matches disk"), Runtime->GetPublishedModuleCount(), Count);
        }
        bool CheckValue(UObject* Object, int32 Expected)
        {
            UFunction* Function = Object ? Object->FindFunction(TEXT("GetValue")) : nullptr;
            if (!Test->TestNotNull(TEXT("Actual generated function exists"), Function)) return false;
            struct FParameters { int32 ReturnValue = MIN_int32; } Parameters;
            Object->ProcessEvent(Function, &Parameters);
            return Test->TestEqual(TEXT("Actual generated function executes the expected body"), Parameters.ReturnValue, Expected);
        }
        bool CheckControl() { return CheckValue(Control.Get(), 1); }
        bool CreateControl()
        {
            UClass* Class = Runtime->FindScriptClass(TEXT("URuntimeWatchedObject"));
            if (!Test->TestNotNull(TEXT("Initial source class is published"), Class)) return false;
            Control.Reset(NewObject<UObject>(GetTransientPackage(), Class));
            return Test->TestNotNull(TEXT("Create a real object from the initial file"), Control.Get());
        }
        bool CheckAdded(int32 Value)
        {
            UClass* Class = Runtime->FindScriptClass(AddedClassName);
            if (!Test->TestNotNull(TEXT("Added file publishes its generated class"), Class)) return false;
            TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
            return Test->TestNotNull(TEXT("Create a real object from the added file"), Object.Get()) && CheckValue(Object.Get(), Value);
        }
        bool Setup()
        {
            GConfig->GetString(FileSetSection, TEXT("SourceFile"), SourceFile, GEngineIni);
            SourceFile = FPaths::ConvertRelativePathToFull(SourceFile);
            FPaths::NormalizeFilename(SourceFile);
            FString SafeRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/automatic-file-set")) + TEXT("/");
            FPaths::NormalizeFilename(SafeRoot);
            if (!Test->TestTrue(TEXT("All file mutations stay in the isolated configured root"),
                SourceFile.StartsWith(SafeRoot, ESearchCase::IgnoreCase) && SourceFile.EndsWith(TEXT(".as")))) return true;
            AddedFile = FPaths::GetPath(SourceFile) / TEXT("AddedFileSet.as");
            if (!Test->TestFalse(TEXT("Additional file is absent at process start"), IFileManager::Get().FileExists(*AddedFile))) return true;
            Runtime = UAngelscriptSubsystem::GetPrimaryEngine();
            if (!Test->TestNotNull(TEXT("Module owns the automatic Runtime"), Runtime)) return true;
            InitialSDK = Runtime->GetScriptEngine();
            const auto Observation = AngelscriptTest::GetRuntimeStartupObservation();
            if (!Test->TestTrue(TEXT("Initial script published before engine initialization on the module owner"),
                Observation.bPublishedBeforeEngineInit && Observation.Runtime == Runtime && Observation.ScriptEngine == InitialSDK)
                || !CheckOwner() || !CheckCounts(1) || !CreateControl() || !CheckControl()) return true;
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(InitialSDK);
            bool bMatchesSource = false;
            if (Context)
                for (const auto& Module : Context->GetActiveModules())
                    for (const auto& Section : Module->Code)
                        bMatchesSource |= FPaths::IsSamePath(Section.AbsoluteFilename, SourceFile);
            if (!Test->TestTrue(TEXT("The mutated source is an actual published module input"), bMatchesSource)
                || !Test->TestTrue(TEXT("Retain initial source for restoration after deleting every file"), FFileHelper::LoadFileToString(InitialSource, *SourceFile))) return true;
            Test->AddInfo(TEXT("AutomaticFileSetSetup BeforeEngineInit=1 SourceMatches=1 OriginalValue=1 Creates=1 Legacy=0"));
            Test->AddExpectedError(TEXT("Hot reload failed due to script compile errors. Keeping all old script code."), EAutomationExpectedErrorFlags::Contains, 1);
            Test->AddExpectedError(TEXT("Automatic source reload failed:"), EAutomationExpectedErrorFlags::Contains, 1);
            if (!Write(AddedFile, TEXT("class UAutomaticFileSetAdded : UObject { UFUNCTION() int GetValue() { return MissingFileSetSymbol; } }\n"))) return true;
            Advance(EPhase::WaitForRejectedAddition);
            return false;
        }
    };
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FRuntimeAutomaticFileSetReloadTest,
    "Angelscript.UnitTest.Runtime.AutomaticFileSetReload",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

void FRuntimeAutomaticFileSetReloadTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    FString SourceFile;
    if (GConfig && GConfig->GetString(FileSetSection, TEXT("SourceFile"), SourceFile, GEngineIni) && !SourceFile.IsEmpty())
    {
        Names.Add(TEXT("DiskFileSetChangesKeepOneModuleRuntime"));
        Commands.Add(TEXT("configured-module-file-set"));
    }
}

bool FRuntimeAutomaticFileSetReloadTest::RunTest(const FString& Parameters)
{
    if (!TestEqual(TEXT("Configured file-set scenario"), Parameters, FString(TEXT("configured-module-file-set")))) return false;
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FAutomaticFileSetReloadCommand>(this));
    return true;
}
#endif
