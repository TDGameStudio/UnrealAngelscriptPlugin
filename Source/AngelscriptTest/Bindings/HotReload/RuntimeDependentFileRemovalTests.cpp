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
    constexpr const TCHAR* DependentFileSection = TEXT("AngelscriptTest.DependentFileRemoval");
    class FDependentFileRemovalCommand final : public IAutomationLatentCommand
    {
    public:
        FDependentFileRemovalCommand(FAutomationTestBase* InTest, bool bInClassDependency)
            : Test(InTest), bClassDependency(bInClassDependency) {}
        bool Update() override
        {
            if (Phase == EPhase::Setup) return Setup();
            if (FPlatformTime::Seconds() > Deadline)
            {
                Test->AddError(FString::Printf(TEXT("Dependent file removal timed out: mode=%s phase=%d sources=%d modules=%d diagnostic=%s"),
                    Mode(), int32(Phase), Runtime->GetDiscoveredSourceCount(), Runtime->GetPublishedModuleCount(), *Runtime->GetDiagnostic()));
                return true;
            }
            if (!CheckOwner()) return true;
            if (Phase == EPhase::WaitForRejection)
            {
                // Detect an incorrectly accepted deletion before invoking an old
                // function that could now point at retired provider code.
                if (Runtime->GetDiscoveredSourceCount() != 2 || Runtime->GetPublishedModuleCount() != 2
                    || Runtime->FindScriptClass(TEXT("UFileDependencyConsumer")) != OriginalClass)
                {
                    Test->AddError(TEXT("Deleting a referenced provider changed the active generation instead of retaining the rejected candidate."));
                    return true;
                }
                if (!Runtime->GetDiagnostic().IsEmpty())
                {
                    if (!Test->TestTrue(TEXT("Rejected dependency deletion identifies the missing provider symbol"),
                        Runtime->GetDiagnostic().Contains(bClassDependency ? TEXT("UFileDependencyPayload") : TEXT("FileDependencySharedValue")))
                        || !CheckValue(11)) return true;
                    auto* Context = FAngelscriptEngine::TryGetByScriptEngine(SDK);
                    if (!Test->TestNotNull(TEXT("Rejected candidate keeps its borrowed context"), Context)
                        || !Test->TestTrue(TEXT("Rejected deletion retains the active provider module"), Context->GetModuleByModuleName(TEXT("AProvider")).IsValid())) return true;
                    Test->AddInfo(FString::Printf(TEXT("DependentRemovalRejected Mode=%s Sources=2 Modules=2 OriginalValue=11 SameClass=1 ProviderVisible=1 SameSDK=1"), Mode()));
                    Object.Reset();
                    if (!Write(ConsumerFile, IndependentConsumer())) return true;
                    Advance(EPhase::WaitForIndependentConsumer);
                }
            }
            else if (Phase == EPhase::WaitForIndependentConsumer && Runtime->GetPublishedModuleCount() == 1)
            {
                if (!CheckCounts(1) || !CreateConsumer() || !CheckValue(29)
                    || !Test->TestTrue(TEXT("Removing the reference clears the rejected candidate diagnostic"), Runtime->GetDiagnostic().IsEmpty())) return true;
                auto* Context = FAngelscriptEngine::TryGetByScriptEngine(SDK);
                if (!Test->TestNotNull(TEXT("Independent consumer retains its Runtime context"), Context)
                    || !Test->TestFalse(TEXT("Accepted deletion removes the provider module lookup"), Context->GetModuleByModuleName(TEXT("AProvider")).IsValid())) return true;
                if (bClassDependency && !Test->TestNull(TEXT("Accepted deletion removes the provider class lookup"), Runtime->FindScriptClass(TEXT("UFileDependencyPayload")))) return true;
                Test->AddInfo(FString::Printf(TEXT("DependentRemovalIndependent Mode=%s Sources=1 Modules=1 Value=29 ProviderVisible=0 DiagnosticCleared=1"), Mode()));
                Object.Reset();
                if (!Write(ProviderFile, Provider(43)) || !Write(ConsumerFile, DependentConsumer())) return true;
                Advance(EPhase::WaitForRestoration);
            }
            else if (Phase == EPhase::WaitForRestoration && Runtime->GetPublishedModuleCount() == 2)
            {
                if (!CheckCounts(2) || !CreateConsumer() || !CheckValue(43)
                    || !Test->TestTrue(TEXT("Restored dependency has no diagnostic"), Runtime->GetDiagnostic().IsEmpty())) return true;
                Test->AddInfo(FString::Printf(TEXT("DependentRemovalRestored Mode=%s Sources=2 Modules=2 Value=43 SameSDK=1"), Mode()));
                if (!Write(ProviderFile, Provider(53))) return true;
                Advance(EPhase::WaitForProviderBody);
            }
            else if (Phase == EPhase::WaitForProviderBody && ReadValue() == 53)
            {
                if (!CheckCounts(2) || !Test->TestTrue(TEXT("Provider body edit leaves diagnostics clear"), Runtime->GetDiagnostic().IsEmpty())) return true;
                Test->AddInfo(FString::Printf(TEXT("DependentRemovalBody Mode=%s Value=53 ExistingConsumer=1 Creates=1 Releases=0 Legacy=0"), Mode()));
                return true;
            }
            return false;
        }

    private:
        enum class EPhase { Setup, WaitForRejection, WaitForIndependentConsumer, WaitForRestoration, WaitForProviderBody };
        FAutomationTestBase* Test;
        bool bClassDependency;
        EPhase Phase = EPhase::Setup;
        FAngelscriptEngine* Runtime = nullptr;
        asIScriptEngine* SDK = nullptr;
        UClass* OriginalClass = nullptr;
        TStrongObjectPtr<UObject> Object;
        FString ProviderFile;
        FString ConsumerFile;
        double Deadline = 0;
        const TCHAR* Mode() const { return bClassDependency ? TEXT("class") : TEXT("function"); }
        void Advance(EPhase Next) { Phase = Next; Deadline = FPlatformTime::Seconds() + 12.0; }
        FString Provider(int32 Value) const
        {
            return bClassDependency
                ? FString::Printf(TEXT("class UFileDependencyPayload : UObject { UFUNCTION() int ProviderValue() { return %d; } }\n"), Value)
                : FString::Printf(TEXT("int FileDependencySharedValue() { return %d; }\n"), Value);
        }
        FString DependentConsumer() const
        {
            return bClassDependency
                ? TEXT("class UFileDependencyConsumer : UFileDependencyPayload { UFUNCTION() int ReadValue() { return ProviderValue(); } }\n")
                : TEXT("class UFileDependencyConsumer : UObject { UFUNCTION() int ReadValue() { return FileDependencySharedValue(); } }\n");
        }
        static FString IndependentConsumer() { return TEXT("class UFileDependencyConsumer : UObject { UFUNCTION() int ReadValue() { return 29; } }\n"); }
        bool Write(const FString& File, const FString& Source) { return Test->TestTrue(TEXT("Write the real dependency fixture file"), FFileHelper::SaveStringToFile(Source, *File)); }
        bool CheckOwner()
        {
            return Test->TestTrue(TEXT("Automatic dependency edits keep the module Runtime"), UAngelscriptSubsystem::GetPrimaryEngine() == Runtime)
                && Test->TestTrue(TEXT("Rejected dependency edits keep Runtime ready"), Runtime->IsReady())
                && Test->TestTrue(TEXT("Dependency edits keep the same SDK"), Runtime->GetScriptEngine() == SDK)
                && Test->TestEqual(TEXT("Dependency edits allocate no additional SDK"), Runtime->GetNativeEngineCreateCount(), uint32(1))
                && Test->TestEqual(TEXT("Dependency edits do not release the active SDK"), Runtime->GetNativeEngineReleaseCount(), uint32(0))
                && Test->TestFalse(TEXT("Legacy Runtime remains dormant"), FAngelscriptEngine::IsInitialized());
        }
        bool CheckCounts(int32 Count) { return Test->TestEqual(TEXT("Published source count matches accepted dependency set"), Runtime->GetDiscoveredSourceCount(), Count) && Test->TestEqual(TEXT("Active module count matches accepted dependency set"), Runtime->GetPublishedModuleCount(), Count); }
        bool CreateConsumer()
        {
            UClass* Class = Runtime->FindScriptClass(TEXT("UFileDependencyConsumer"));
            if (!Test->TestNotNull(TEXT("Accepted dependency consumer class exists"), Class)) return false;
            Object.Reset(NewObject<UObject>(GetTransientPackage(), Class));
            return Test->TestNotNull(TEXT("Instantiate the accepted consumer class"), Object.Get());
        }
        int32 ReadValue() const
        {
            UFunction* Function = Object ? Object->FindFunction(TEXT("ReadValue")) : nullptr;
            if (!Function) return MIN_int32;
            struct FParameters { int32 ReturnValue = MIN_int32; } Parameters;
            Object->ProcessEvent(Function, &Parameters);
            return Parameters.ReturnValue;
        }
        bool CheckValue(int32 Expected) { return Test->TestEqual(TEXT("Actual consumer dispatch uses its accepted provider"), ReadValue(), Expected); }
        bool Setup()
        {
            FString SourceRoot;
            GConfig->GetString(DependentFileSection, TEXT("SourceRoot"), SourceRoot, GEngineIni);
            SourceRoot = FPaths::ConvertRelativePathToFull(SourceRoot);
            FPaths::NormalizeDirectoryName(SourceRoot);
            FString SafeRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/dependent-file-removal")) + TEXT("/");
            FPaths::NormalizeFilename(SafeRoot);
            if (!Test->TestTrue(TEXT("Mutate only the isolated configured dependency fixture"), SourceRoot.StartsWith(SafeRoot, ESearchCase::IgnoreCase))) return true;
            ProviderFile = SourceRoot / TEXT("AProvider.as");
            ConsumerFile = SourceRoot / TEXT("ZConsumer.as");
            Runtime = UAngelscriptSubsystem::GetPrimaryEngine();
            if (!Test->TestNotNull(TEXT("Module owns the dependency Runtime"), Runtime)) return true;
            SDK = Runtime->GetScriptEngine();
            const auto Observation = AngelscriptTest::GetRuntimeStartupObservation();
            if (!Test->TestTrue(TEXT("Both real files publish before engine initialization"), Observation.bPublishedBeforeEngineInit && Observation.Runtime == Runtime && Observation.ScriptEngine == SDK)
                || !CheckOwner() || !CheckCounts(2) || !CreateConsumer() || !CheckValue(11)) return true;
            OriginalClass = Object->GetClass();
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(SDK);
            bool bProviderSource = false, bConsumerSource = false;
            if (Context)
                for (const auto& Module : Context->GetActiveModules())
                    for (const auto& Section : Module->Code)
                    {
                        bProviderSource |= FPaths::IsSamePath(Section.AbsoluteFilename, ProviderFile);
                        bConsumerSource |= FPaths::IsSamePath(Section.AbsoluteFilename, ConsumerFile);
                    }
            if (!Test->TestTrue(TEXT("Both edited files are actual published inputs"), bProviderSource && bConsumerSource)) return true;
            Test->AddInfo(FString::Printf(TEXT("DependentRemovalSetup Mode=%s BeforeEngineInit=1 Sources=2 Modules=2 Value=11 SourceMatches=1 Creates=1"), Mode()));
            Test->AddExpectedError(TEXT("Hot reload failed due to script compile errors. Keeping all old script code."), EAutomationExpectedErrorFlags::Contains, 0);
            Test->AddExpectedError(TEXT("Automatic source reload failed:"), EAutomationExpectedErrorFlags::Contains, 1);
            if (!Test->TestTrue(TEXT("Delete the real referenced provider file"), IFileManager::Get().Delete(*ProviderFile))) return true;
            Test->AddInfo(FString::Printf(TEXT("DependentRemovalDelete Mode=%s ManualReloadCalls=0"), Mode()));
            Advance(EPhase::WaitForRejection);
            return false;
        }
    };
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FRuntimeDependentFileRemovalTest,
    "Angelscript.UnitTest.Runtime.DependentFileRemoval",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

void FRuntimeDependentFileRemovalTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    FString SourceRoot, Mode;
    if (!GConfig || !GConfig->GetString(DependentFileSection, TEXT("SourceRoot"), SourceRoot, GEngineIni) || SourceRoot.IsEmpty()) return;
    GConfig->GetString(DependentFileSection, TEXT("Mode"), Mode, GEngineIni);
    if (Mode == TEXT("function")) { Names.Add(TEXT("DeletedFunctionProviderRetainsAndRecoversConsumer")); Commands.Add(Mode); }
    if (Mode == TEXT("class")) { Names.Add(TEXT("DeletedBaseClassRetainsAndRecoversConsumer")); Commands.Add(Mode); }
}

bool FRuntimeDependentFileRemovalTest::RunTest(const FString& Parameters)
{
    if (!TestTrue(TEXT("Explicit dependent-file scenario"), Parameters == TEXT("function") || Parameters == TEXT("class"))) return false;
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FDependentFileRemovalCommand>(this, Parameters == TEXT("class")));
    return true;
}
#endif
