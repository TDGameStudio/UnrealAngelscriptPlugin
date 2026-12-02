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
    constexpr const TCHAR* RootRecreationSection = TEXT("AngelscriptTest.AutomaticRootRecreation");
    class FAutomaticRootRecreationCommand final : public IAutomationLatentCommand
    {
    public:
        explicit FAutomaticRootRecreationCommand(FAutomationTestBase* InTest) : Test(InTest) {}
        bool Update() override
        {
            if (Phase == EPhase::Setup) return Setup();
            if (Phase == EPhase::WaitForRemoval)
            {
                if (FPlatformTime::Seconds() < Deadline) return false;
                if (!CheckIdentity() || !Test->TestEqual(TEXT("The missing root retains its last accepted body"), ReadValue(), 1)
                    || !Test->TestFalse(TEXT("The configured source directory was actually removed"), IFileManager::Get().DirectoryExists(*SourceRoot))) return true;
                Test->AddInfo(TEXT("RootRecreationRemoved DirectoryAbsent=1 Value=1 SameRuntime=1 SameSDK=1 SameClass=1"));
                if (!Test->TestTrue(TEXT("Recreate only the isolated configured source directory"), IFileManager::Get().MakeDirectory(*SourceRoot))
                    || !Write(2)) return true;
                Test->AddInfo(TEXT("RootRecreationSave Value=2 ManualStartCalls=0 ManualReloadCalls=0"));
                Advance(EPhase::WaitForRecreation);
                return false;
            }
            if (Phase == EPhase::WaitForStop)
            {
                if (FPlatformTime::Seconds() < Deadline) return false;
                if (!Test->TestEqual(TEXT("A later root save leaves the Runtime stopped"), int32(Runtime->GetState()), int32(EAngelscriptEngineState::Stopped))
                    || !Test->TestNull(TEXT("Stopped Runtime releases its only SDK"), Runtime->GetScriptEngine())
                    || !Test->TestEqual(TEXT("Root recreation never creates another SDK"), Runtime->GetNativeEngineCreateCount(), uint32(1))
                    || !Test->TestEqual(TEXT("Stop releases the SDK exactly once"), Runtime->GetNativeEngineReleaseCount(), uint32(1))) return true;
                Test->AddInfo(TEXT("RootRecreationStopped Creates=1 Releases=1 LaterSaveIgnored=1"));
                return true;
            }
            if (FPlatformTime::Seconds() > Deadline)
            {
                Test->AddError(FString::Printf(TEXT("Automatic root recreation timed out: phase=%d value=%d sources=%d modules=%d creates=%u releases=%u diagnostic=%s"),
                    int32(Phase), ReadValue(), Runtime->GetDiscoveredSourceCount(), Runtime->GetPublishedModuleCount(),
                    Runtime->GetNativeEngineCreateCount(), Runtime->GetNativeEngineReleaseCount(), *Runtime->GetDiagnostic()));
                return true;
            }
            if (Phase == EPhase::WaitForRecreation && ReadValue() == 2)
            {
                if (!CheckIdentity() || !Test->TestTrue(TEXT("Recreated root clears the temporary source diagnostic"), Runtime->GetDiagnostic().IsEmpty())) return true;
                Test->AddInfo(TEXT("RootRecreationApplied Value=2 SameObject=1 SameRuntime=1 SameSDK=1 SameClass=1 Sources=1 Modules=1"));
                if (!Write(3)) return true;
                Advance(EPhase::WaitForBody);
            }
            else if (Phase == EPhase::WaitForBody && ReadValue() == 3)
            {
                if (!CheckIdentity()) return true;
                Test->AddInfo(TEXT("RootRecreationBody Value=3 SameObject=1 SameRuntime=1 SameSDK=1 SameClass=1"));
                Runtime->Stop();
                if (!Write(4)) return true;
                Phase = EPhase::WaitForStop;
                Deadline = FPlatformTime::Seconds() + 0.5;
            }
            return false;
        }
    private:
        enum class EPhase { Setup, WaitForRemoval, WaitForRecreation, WaitForBody, WaitForStop };
        FAutomationTestBase* Test;
        EPhase Phase = EPhase::Setup;
        FAngelscriptEngine* Runtime = nullptr;
        asIScriptEngine* InitialSDK = nullptr;
        UClass* InitialClass = nullptr;
        TStrongObjectPtr<UObject> Object;
        FString SourceRoot;
        FString SourceFile;
        FString InitialSource;
        double Deadline = 0;
        void Advance(EPhase Next) { Phase = Next; Deadline = FPlatformTime::Seconds() + 8.0; }
        int32 ReadValue() const
        {
            UFunction* Function = Object ? Object->FindFunction(TEXT("GetValue")) : nullptr;
            if (!Function) return MIN_int32;
            struct FParameters { int32 ReturnValue = MIN_int32; } Parameters;
            Object->ProcessEvent(Function, &Parameters);
            return Parameters.ReturnValue;
        }
        bool Write(int32 Value)
        {
            const FString Source = InitialSource.Replace(TEXT("return 1;"), *FString::Printf(TEXT("return %d;"), Value));
            return Test->TestTrue(TEXT("Save the actual configured root source"), FFileHelper::SaveStringToFile(Source, *SourceFile));
        }
        bool CheckIdentity()
        {
            return Test->TestTrue(TEXT("Root recreation keeps the sole module Runtime"), UAngelscriptSubsystem::GetPrimaryEngine() == Runtime && Runtime->IsReady())
                && Test->TestTrue(TEXT("Root recreation keeps its active SDK"), Runtime->GetScriptEngine() == InitialSDK)
                && Test->TestTrue(TEXT("Root recreation preserves the live object's class"), Object && Object->GetClass() == InitialClass
                    && Runtime->FindScriptClass(TEXT("URuntimeWatchedObject")) == InitialClass)
                && Test->TestEqual(TEXT("The recreated source set has one file"), Runtime->GetDiscoveredSourceCount(), 1)
                && Test->TestEqual(TEXT("The recreated source set has one module"), Runtime->GetPublishedModuleCount(), 1)
                && Test->TestEqual(TEXT("Only one SDK was created"), Runtime->GetNativeEngineCreateCount(), uint32(1))
                && Test->TestEqual(TEXT("The live SDK has not been released"), Runtime->GetNativeEngineReleaseCount(), uint32(0))
                && Test->TestFalse(TEXT("The legacy Runtime remains dormant"), FAngelscriptEngine::IsInitialized());
        }
        bool Setup()
        {
            GConfig->GetString(RootRecreationSection, TEXT("SourceFile"), SourceFile, GEngineIni);
            SourceFile = FPaths::ConvertRelativePathToFull(SourceFile);
            FPaths::NormalizeFilename(SourceFile);
            SourceRoot = FPaths::GetPath(SourceFile);
            FString SafeRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/root-recreation"));
            FPaths::NormalizeDirectoryName(SafeRoot);
            if (!Test->TestTrue(TEXT("The absolute deletion target stays within the isolated fixture directory"),
                FPaths::IsUnderDirectory(SourceRoot, SafeRoot) && SourceRoot != SafeRoot
                    && FPaths::GetCleanFilename(SourceRoot) == TEXT("Sources") && FPaths::GetCleanFilename(SourceFile) == TEXT("WatchedEntry.as"))
                || !Test->TestTrue(TEXT("The configured directory exists at real process startup"), IFileManager::Get().DirectoryExists(*SourceRoot))) return true;
            Runtime = UAngelscriptSubsystem::GetPrimaryEngine();
            if (!Test->TestNotNull(TEXT("Module owns the automatically started Runtime"), Runtime)) return true;
            InitialSDK = Runtime->GetScriptEngine();
            InitialClass = Runtime->FindScriptClass(TEXT("URuntimeWatchedObject"));
            if (!Test->TestNotNull(TEXT("The original script class is published"), InitialClass)) return true;
            Object.Reset(NewObject<UObject>(GetTransientPackage(), InitialClass));
            const auto Observation = AngelscriptTest::GetRuntimeStartupObservation();
            if (!Test->TestTrue(TEXT("Real module startup published this script before engine initialization"), Observation.bPublishedBeforeEngineInit
                    && Observation.Runtime == Runtime && Observation.ScriptEngine == InitialSDK)
                || !CheckIdentity() || !Test->TestEqual(TEXT("The original source executes before removal"), ReadValue(), 1)
                || !Test->TestTrue(TEXT("Retain the exact initial disk source"), FFileHelper::LoadFileToString(InitialSource, *SourceFile))
                || !Test->TestTrue(TEXT("The fixture contains the expected editable body"), InitialSource.Contains(TEXT("return 1;")))) return true;
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(InitialSDK);
            bool bMatchesSource = false;
            if (Context) for (const auto& Module : Context->GetActiveModules()) for (const auto& Section : Module->Code)
                bMatchesSource |= FPaths::IsSamePath(Section.AbsoluteFilename, SourceFile);
            if (!Test->TestTrue(TEXT("The deleted file is the real published module input"), bMatchesSource)) return true;
            Test->AddInfo(TEXT("RootRecreationSetup BeforeEngineInit=1 SourceMatches=1 Value=1 Creates=1 Legacy=0"));
            // A callback may observe the temporary absence before recreation.
            // Suppress only this exact fixture's expected diagnostic, if emitted.
            Test->AddExpectedMessagePlain(TEXT("Automatic source reload failed: Source directory does not exist: ") + SourceRoot,
                ELogVerbosity::Error, EAutomationExpectedMessageFlags::Exact, -1);
            // Delete the one known fixture file, then its empty directory. Never
            // recursively delete a configured tree or remove unexpected files.
            if (!Test->TestTrue(TEXT("Remove only the verified fixture source file"), IFileManager::Get().Delete(*SourceFile, true))
                || !Test->TestTrue(TEXT("Remove only the now-empty verified fixture directory"), IFileManager::Get().DeleteDirectory(*SourceRoot, true, false))) return true;
            Phase = EPhase::WaitForRemoval;
            Deadline = FPlatformTime::Seconds() + 0.5;
            return false;
        }
    };
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FRuntimeAutomaticRootRecreationTest,
    "Angelscript.UnitTest.Runtime.AutomaticRootRecreation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

void FRuntimeAutomaticRootRecreationTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    FString SourceFile;
    if (GConfig && GConfig->GetString(RootRecreationSection, TEXT("SourceFile"), SourceFile, GEngineIni) && !SourceFile.IsEmpty())
    {
        Names.Add(TEXT("RecreatedDirectoryUpdatesTheLiveObject"));
        Commands.Add(TEXT("configured-root-recreation"));
    }
}

bool FRuntimeAutomaticRootRecreationTest::RunTest(const FString& Parameters)
{
    if (!TestEqual(TEXT("Explicit root-recreation scenario"), Parameters, FString(TEXT("configured-root-recreation")))) return false;
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FAutomaticRootRecreationCommand>(this));
    return true;
}
#endif
