#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Bindings/Support/RuntimeAutomaticStartupProbe.h"
#include "Core/AngelscriptRuntimeModule.h"
#include "Core/AngelscriptSubsystem.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/PlatformTime.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

namespace
{
    constexpr const TCHAR* AutomaticReloadSection = TEXT("AngelscriptTest.AutomaticSourceReload");
    class FAutomaticSourceReloadCommand final : public IAutomationLatentCommand
    {
    public:
        explicit FAutomaticSourceReloadCommand(FAutomationTestBase* InTest) : Test(InTest) {}
        bool Update() override
        {
            if (Phase == EPhase::Setup) return Setup();
            const int32 Current = ReadValue();
            if (FPlatformTime::Seconds() > Deadline)
            {
                Test->AddInfo(FString::Printf(TEXT("AutomaticReloadTimeout phase=%d current=%d Ready=%d Creates=%u Releases=%u Diagnostic=%s"),
                    int32(Phase), Current, Runtime->IsReady(), Runtime->GetNativeEngineCreateCount(), Runtime->GetNativeEngineReleaseCount(), *Runtime->GetDiagnostic()));
                return Fail(TEXT("Saving a disk source did not complete automatic module Runtime reload before timeout."));
            }
            if (Phase == EPhase::WaitForEdit && Current == 2)
            {
                if (!CheckIdentity()) return true;
                Test->AddInfo(TEXT("AutomaticReloadEdit Value=2 SameRuntime=1 SameSDK=1 SameClass=1 Creates=1 Releases=0"));
                Test->AddExpectedError(TEXT("Hot reload failed due to script compile errors. Keeping all old script code."), EAutomationExpectedErrorFlags::Contains, 1);
                Test->AddExpectedError(TEXT("Automatic source reload failed:"), EAutomationExpectedErrorFlags::Contains, 1);
                if (!Write(InitialSource + TEXT("\nthis is not valid AS @\n"))) return true;
                Phase = EPhase::WaitForFailure;
                Deadline = FPlatformTime::Seconds() + 8.0;
            }
            else if (Phase == EPhase::WaitForFailure && !Runtime->GetDiagnostic().IsEmpty())
            {
                if (!Test->TestEqual(TEXT("Rejected disk edit keeps the last accepted body"), Current, int32(2)) || !CheckIdentity()) return true;
                Test->AddInfo(TEXT("AutomaticReloadFailure Value=2 Diagnostic=1 SameRuntime=1 SameSDK=1 Ready=1"));
                if (!Write(InitialSource.Replace(TEXT("return 1;"), TEXT("return 3;")))) return true;
                Phase = EPhase::WaitForRecovery;
                Deadline = FPlatformTime::Seconds() + 8.0;
            }
            else if (Phase == EPhase::WaitForRecovery && Current == 3)
            {
                if (!CheckIdentity() || !Test->TestTrue(TEXT("Successful later disk edit clears reload diagnostics"), Runtime->GetDiagnostic().IsEmpty())) return true;
                Test->AddInfo(TEXT("AutomaticReloadRecovery Value=3 SameRuntime=1 SameSDK=1 SameClass=1 Creates=1 Releases=0 Legacy=0"));
                return true;
            }
            return false;
        }
    private:
        enum class EPhase { Setup, WaitForEdit, WaitForFailure, WaitForRecovery };
        FAutomationTestBase* Test;
        EPhase Phase = EPhase::Setup;
        FAngelscriptEngine* Runtime = nullptr;
        asIScriptEngine* InitialSDK = nullptr;
        UClass* InitialClass = nullptr;
        TStrongObjectPtr<UObject> Object;
        FString SourceFile;
        FString InitialSource;
        double Deadline = 0;
        bool Fail(const TCHAR* Message) { Test->AddError(Message); return true; }
        int32 ReadValue() const
        {
            UFunction* Function = Object ? Object->FindFunction(TEXT("GetValue")) : nullptr;
            if (!Function) return MIN_int32;
            struct FParameters { int32 ReturnValue = MIN_int32; } Parameters;
            Object->ProcessEvent(Function, &Parameters);
            return Parameters.ReturnValue;
        }
        bool CheckIdentity()
        {
            return Test->TestTrue(TEXT("Module keeps its Runtime owner during automatic reload"), UAngelscriptSubsystem::GetPrimaryEngine() == Runtime)
                && Test->TestTrue(TEXT("Automatic reload keeps the native SDK"), Runtime->GetScriptEngine() == InitialSDK)
                && Test->TestTrue(TEXT("Compatible automatic edits keep the generated class"), Object->GetClass() == InitialClass && Runtime->FindScriptClass(TEXT("URuntimeWatchedObject")) == InitialClass)
                && Test->TestTrue(TEXT("Failed candidate keeps Runtime ready"), Runtime->IsReady())
                && Test->TestEqual(TEXT("No new SDK is created for a disk edit"), Runtime->GetNativeEngineCreateCount(), uint32(1))
                && Test->TestEqual(TEXT("SDK survives all disk edits"), Runtime->GetNativeEngineReleaseCount(), uint32(0))
                && Test->TestFalse(TEXT("Legacy global engine remains dormant"), FAngelscriptEngine::IsInitialized());
        }
        bool Write(const FString& Source)
        {
            return Test->TestTrue(TEXT("Write the real configured module source"), FFileHelper::SaveStringToFile(Source, *SourceFile));
        }
        bool Setup()
        {
            GConfig->GetString(AutomaticReloadSection, TEXT("SourceFile"), SourceFile, GEngineIni);
            SourceFile = FPaths::ConvertRelativePathToFull(SourceFile);
            FPaths::NormalizeFilename(SourceFile);
            FString SafeRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/automatic-reload")) + TEXT("/");
            FPaths::NormalizeFilename(SafeRoot);
            if (!Test->TestTrue(TEXT("Source write stays in the isolated automatic reload fixture"), SourceFile.StartsWith(SafeRoot, ESearchCase::IgnoreCase) && SourceFile.EndsWith(TEXT(".as")))) return true;
            Runtime = UAngelscriptSubsystem::GetPrimaryEngine();
            if (!Test->TestNotNull(TEXT("Module owns the automatic Runtime"), Runtime)
                || !Test->TestTrue(TEXT("Configured disk script published during module startup"), Runtime->IsReady())) return true;
            InitialSDK = Runtime->GetScriptEngine();
            const auto Observation = AngelscriptTest::GetRuntimeStartupObservation();
            if (!Test->TestTrue(TEXT("Initial publication preceded engine initialization"), Observation.bPublishedBeforeEngineInit && Observation.Runtime == Runtime && Observation.ScriptEngine == InitialSDK)) return true;
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(InitialSDK);
            bool bMatchesSource = false;
            if (Context)
                for (const auto& Module : Context->GetActiveModules())
                    for (const auto& Section : Module->Code)
                        bMatchesSource |= FPaths::IsSamePath(Section.AbsoluteFilename, SourceFile);
            if (!Test->TestTrue(TEXT("The edited file is an actual published module source"), bMatchesSource)) return true;
            InitialClass = Runtime->FindScriptClass(TEXT("URuntimeWatchedObject"));
            if (!Test->TestNotNull(TEXT("Published watched source class"), InitialClass)) return true;
            Object.Reset(NewObject<UObject>(GetTransientPackage(), InitialClass));
            if (!Test->TestNotNull(TEXT("Existing object survives disk edits"), Object.Get())
                || !Test->TestEqual(TEXT("Initial disk body"), ReadValue(), int32(1))
                || !CheckIdentity()
                || !Test->TestTrue(TEXT("Read the original configured source"), FFileHelper::LoadFileToString(InitialSource, *SourceFile))
                || !Test->TestTrue(TEXT("Fixture has one replaceable initial body"), InitialSource.Contains(TEXT("return 1;")))) return true;
            Test->AddInfo(TEXT("AutomaticReloadSetup Owner=module BeforeEngineInit=1 SourceMatches=1 Creates=1 Initial=1 Legacy=0"));
            if (!Write(InitialSource.Replace(TEXT("return 1;"), TEXT("return 2;")))) return true;
            Test->AddInfo(TEXT("AutomaticReloadSave WrittenValue=2 ManualReloadCalls=0"));
            Phase = EPhase::WaitForEdit;
            Deadline = FPlatformTime::Seconds() + 8.0;
            return false;
        }
    };
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FRuntimeAutomaticSourceReloadTest,
    "Angelscript.UnitTest.Runtime.AutomaticSourceReload",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

void FRuntimeAutomaticSourceReloadTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    FString SourceFile;
    // This process-start fixture is registered only when explicitly configured.
    // Ordinary corpus discovery does not count an unexecuted no-op as a pass.
    if (GConfig && GConfig->GetString(AutomaticReloadSection, TEXT("SourceFile"), SourceFile, GEngineIni) && !SourceFile.IsEmpty())
    {
        Names.Add(TEXT("DiskEditsKeepOneModuleRuntime"));
        Commands.Add(TEXT("configured-module-source"));
    }
}

bool FRuntimeAutomaticSourceReloadTest::RunTest(const FString& Parameters)
{
    if (!TestEqual(TEXT("Configured module-source scenario"), Parameters, FString(TEXT("configured-module-source")))) return false;
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FAutomaticSourceReloadCommand>(this));
    return true;
}
#endif
