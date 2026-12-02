#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Bindings/Support/RuntimeAutomaticStartupProbe.h"
#include "Core/AngelscriptRuntimeModule.h"
#include "Core/AngelscriptSubsystem.h"
#include "Core/AngelscriptEngine.h"
#include "Engine/Engine.h"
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
    constexpr const TCHAR* InitialSourceSection = TEXT("AngelscriptTest.InitialSourceRecovery");

    class FInitialSourceRecoveryCommand final : public IAutomationLatentCommand
    {
    public:
        FInitialSourceRecoveryCommand(FAutomationTestBase* InTest, bool bInFailedSource, bool bInMissingRoot)
            : Test(InTest), bFailedSource(bInFailedSource), bMissingRoot(bInMissingRoot) {}
        ~FInitialSourceRecoveryCommand()
        {
            if (Runtime) Runtime->OnInitialGenerationReady().Remove(ReadyHandle);
        }
        bool Update() override
        {
            if (Phase == EPhase::Setup) return Setup();
            if (Phase == EPhase::WaitForUnrelatedChange)
            {
                if (FPlatformTime::Seconds() < Deadline) return false;
                if (!CheckOwner() || !CheckCounts(1, 1)
                    || !Test->TestEqual(TEXT("A sibling source does not retry the missing configured root"), int32(Runtime->GetState()), int32(EAngelscriptEngineState::Failed))
                    || !Test->TestEqual(TEXT("Unrelated changes preserve the original missing-root diagnostic"), Runtime->GetDiagnostic(), InitialDiagnostic)
                    || !Test->TestFalse(TEXT("The configured directory is still absent before its creation"), IFileManager::Get().DirectoryExists(*FPaths::GetPath(SourceFile)))) return true;
                Test->AddInfo(TEXT("InitialRecoveryUnrelated Mode=missing Creates=1 Releases=1 Ignored=1"));
                if (!Test->TestTrue(TEXT("Create the previously missing configured directory"), IFileManager::Get().MakeDirectory(*FPaths::GetPath(SourceFile), true))
                    || !Write(41)) return true;
                Test->AddInfo(TEXT("InitialRecoverySave Mode=missing ManualStartCalls=0 ManualReloadCalls=0"));
                Phase = EPhase::WaitForPublication;
                Deadline = FPlatformTime::Seconds() + 8.0;
                return false;
            }
            if (Phase == EPhase::WaitForStop)
            {
                if (FPlatformTime::Seconds() < Deadline) return false;
                if (!Test->TestEqual(TEXT("Stopped Runtime ignores a later save"), int32(Runtime->GetState()), int32(EAngelscriptEngineState::Stopped))
                    || !Test->TestNull(TEXT("Stopped Runtime has no SDK"), Runtime->GetScriptEngine())
                    || !CheckCounts(ExpectedCreates(), ExpectedCreates())
                    || !Test->TestEqual(TEXT("Stop and later save publish no second initial generation"), ReadyNotifications, 1)) return true;
                Test->AddInfo(FString::Printf(TEXT("InitialRecoveryStopped Mode=%s Creates=%u Releases=%u ReadyNotifications=1 FileChangeIgnored=1"), Mode(), Runtime->GetNativeEngineCreateCount(), Runtime->GetNativeEngineReleaseCount()));
                return true;
            }
            if (FPlatformTime::Seconds() > Deadline)
            {
                Test->AddError(FString::Printf(TEXT("Initial source recovery timed out: mode=%s phase=%d state=%d sources=%d modules=%d creates=%u releases=%u readyNotifications=%d diagnostic=%s"),
                    Mode(), int32(Phase), int32(Runtime->GetState()), Runtime->GetDiscoveredSourceCount(), Runtime->GetPublishedModuleCount(),
                    Runtime->GetNativeEngineCreateCount(), Runtime->GetNativeEngineReleaseCount(), ReadyNotifications, *Runtime->GetDiagnostic()));
                return true;
            }
            if (Phase == EPhase::WaitForPublication && Runtime->IsReady())
            {
                if (!CheckOwner() || !CheckCounts(ExpectedCreates(), ExpectedCreates() - 1)
                    || !Test->TestTrue(TEXT("Late first publication can use engine services"), Runtime->CanTick())
                    || !Test->TestTrue(TEXT("Late publication clears the startup diagnostic"), Runtime->GetDiagnostic().IsEmpty())
                    || !Test->TestEqual(TEXT("Initial generation notification fires once after recovery"), ReadyNotifications, 1)
                    || !Test->TestTrue(TEXT("Late ready callback runs after compiler scope and engine initialization"), bObservedLatePublication)) return true;
                if (!bFailedSource && !bMissingRoot && !Test->TestTrue(TEXT("First file reuses the prepared Host SDK"), Runtime->GetScriptEngine() == InitialSDK)) return true;
                PublishedSDK = Runtime->GetScriptEngine();
                UClass* Class = Runtime->FindScriptClass(TEXT("UAutomaticInitialSourceObject"));
                if (!Test->TestNotNull(TEXT("Saved source publishes its real generated class"), Class)) return true;
                Object.Reset(NewObject<UObject>(GetTransientPackage(), Class));
                if (!Test->TestNotNull(TEXT("Recovered class creates a real UObject"), Object.Get()) || !CheckValue(41)) return true;
                auto* Context = FAngelscriptEngine::TryGetByScriptEngine(PublishedSDK);
                bool bSourceMatches = false;
                if (Context)
                    for (const auto& Module : Context->GetActiveModules())
                        for (const auto& Section : Module->Code)
                            bSourceMatches |= FPaths::IsSamePath(Section.AbsoluteFilename, SourceFile);
                if (!Test->TestTrue(TEXT("The saved file is the actual published source"), bSourceMatches)) return true;
                Test->AddInfo(FString::Printf(TEXT("InitialRecoveryPublished Mode=%s Value=41 ReadyNotifications=1 BeforeEngineInit=0 SourceMatches=1 CanTick=1 Creates=%u Releases=%u"), Mode(), Runtime->GetNativeEngineCreateCount(), Runtime->GetNativeEngineReleaseCount()));
                if (!Write(42)) return true;
                Phase = EPhase::WaitForBody;
                Deadline = FPlatformTime::Seconds() + 8.0;
            }
            else if (Phase == EPhase::WaitForBody && ReadValue() == 42)
            {
                if (!CheckOwner() || !CheckCounts(ExpectedCreates(), ExpectedCreates() - 1)
                    || !Test->TestTrue(TEXT("Later saves keep the published SDK"), Runtime->GetScriptEngine() == PublishedSDK)
                    || !Test->TestEqual(TEXT("Body save does not repeat initial publication"), ReadyNotifications, 1)) return true;
                Test->AddInfo(FString::Printf(TEXT("InitialRecoveryBody Mode=%s Value=42 SameSDK=1 ReadyNotifications=1"), Mode()));
                Runtime->Stop();
                if (!Write(43)) return true;
                Phase = EPhase::WaitForStop;
                Deadline = FPlatformTime::Seconds() + 0.5;
            }
            return false;
        }

    private:
        enum class EPhase { Setup, WaitForUnrelatedChange, WaitForPublication, WaitForBody, WaitForStop };
        FAutomationTestBase* Test;
        bool bFailedSource;
        bool bMissingRoot;
        EPhase Phase = EPhase::Setup;
        FAngelscriptEngine* Runtime = nullptr;
        asIScriptEngine* InitialSDK = nullptr;
        asIScriptEngine* PublishedSDK = nullptr;
        FDelegateHandle ReadyHandle;
        int32 ReadyNotifications = 0;
        bool bObservedLatePublication = false;
        TStrongObjectPtr<UObject> Object;
        FString SourceFile;
        FString InitialDiagnostic;
        double Deadline = 0;
        const TCHAR* Mode() const { return bMissingRoot ? TEXT("missing") : bFailedSource ? TEXT("failed") : TEXT("empty"); }
        uint32 ExpectedCreates() const { return bFailedSource || bMissingRoot ? 2u : 1u; }
        bool CheckOwner()
        {
            return Test->TestTrue(TEXT("Recovery keeps the module Runtime owner"), UAngelscriptSubsystem::GetPrimaryEngine() == Runtime)
                && Test->TestFalse(TEXT("Legacy Runtime remains dormant throughout recovery"), FAngelscriptEngine::IsInitialized());
        }
        bool CheckCounts(uint32 Creates, uint32 Releases)
        {
            return Test->TestEqual(TEXT("Expected total Runtime-owned SDK allocations"), Runtime->GetNativeEngineCreateCount(), Creates)
                && Test->TestEqual(TEXT("Failed candidates and stopped SDKs release exactly once"), Runtime->GetNativeEngineReleaseCount(), Releases);
        }
        int32 ReadValue() const
        {
            UFunction* Function = Object ? Object->FindFunction(TEXT("GetValue")) : nullptr;
            if (!Function) return MIN_int32;
            struct FParameters { int32 ReturnValue = MIN_int32; } Parameters;
            Object->ProcessEvent(Function, &Parameters);
            return Parameters.ReturnValue;
        }
        bool CheckValue(int32 Value) { return Test->TestEqual(TEXT("Recovered generated function executes its saved body"), ReadValue(), Value); }
        bool Write(int32 Value)
        {
            const FString Source = FString::Printf(TEXT("class UAutomaticInitialSourceObject : UObject { UFUNCTION() int GetValue() { return %d; } }\n"), Value);
            return Test->TestTrue(TEXT("Save the actual configured source file"), FFileHelper::SaveStringToFile(Source, *SourceFile));
        }
        bool Setup()
        {
            GConfig->GetString(InitialSourceSection, TEXT("SourceFile"), SourceFile, GEngineIni);
            SourceFile = FPaths::ConvertRelativePathToFull(SourceFile);
            FPaths::NormalizeFilename(SourceFile);
            FString SafeRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/initial-source-recovery")) + TEXT("/");
            FPaths::NormalizeFilename(SafeRoot);
            if (!Test->TestTrue(TEXT("Recovery writes only its isolated process-start fixture"), SourceFile.StartsWith(SafeRoot, ESearchCase::IgnoreCase) && SourceFile.EndsWith(TEXT(".as")))) return true;
            Runtime = UAngelscriptSubsystem::GetPrimaryEngine();
            if (!Test->TestNotNull(TEXT("Module owns the startup Runtime"), Runtime) || !CheckOwner()) return true;
            const auto Observation = AngelscriptTest::GetRuntimeStartupObservation();
            if (!Test->TestTrue(TEXT("Real module startup waited for successful Host completion"), Observation.bInstalled && Observation.bWaitedForHost && Observation.bHostSucceeded)
                || !Test->TestFalse(TEXT("Process start has not published a usable script generation"), Runtime->IsReady())
                || !Test->TestNull(TEXT("No class is published before a valid saved file"), Runtime->FindScriptClass(TEXT("UAutomaticInitialSourceObject")))) return true;
            InitialSDK = Runtime->GetScriptEngine();
            if (bMissingRoot)
            {
                const FString SourceRoot = FPaths::GetPath(SourceFile);
                InitialDiagnostic = Runtime->GetDiagnostic();
                if (!Test->TestEqual(TEXT("A missing source directory reports startup failure"), int32(Runtime->GetState()), int32(EAngelscriptEngineState::Failed))
                    || !Test->TestFalse(TEXT("The source root did not exist during real module startup"), IFileManager::Get().DirectoryExists(*SourceRoot))
                    || !Test->TestFalse(TEXT("The initial source file does not exist"), IFileManager::Get().FileExists(*SourceFile))
                    || !Test->TestNull(TEXT("The missing-root candidate released its SDK"), InitialSDK)
                    || !Test->TestTrue(TEXT("Startup diagnostic identifies the missing directory"), InitialDiagnostic.Contains(SourceRoot))
                    || !Test->TestEqual(TEXT("A missing root discovers no sources"), Runtime->GetDiscoveredSourceCount(), 0)
                    || !CheckCounts(1, 1)) return true;
            }
            else if (bFailedSource)
            {
                if (!Test->TestEqual(TEXT("Bad initial source reports startup failure"), int32(Runtime->GetState()), int32(EAngelscriptEngineState::Failed))
                    || !Test->TestNull(TEXT("Failed initial candidate releases its SDK"), InitialSDK)
                    || !Test->TestTrue(TEXT("Initial source error is retained"), Runtime->GetDiagnostic().Contains(TEXT("MissingInitialSymbol")))
                    || !CheckCounts(1, 1)) return true;
            }
            else
            {
                if (!Test->TestEqual(TEXT("An empty directory prepares only Host definitions"), int32(Runtime->GetState()), int32(EAngelscriptEngineState::HostReady))
                    || !Test->TestNotNull(TEXT("Empty startup retains the prepared SDK"), InitialSDK)
                    || !Test->TestEqual(TEXT("Empty directory discovers no sources"), Runtime->GetDiscoveredSourceCount(), 0)
                    || !Test->TestTrue(TEXT("Empty startup has no script error"), Runtime->GetDiagnostic().IsEmpty())
                    || !CheckCounts(1, 0)) return true;
            }
            if (!Test->TestEqual(TEXT("No generation is published before recovery"), Runtime->GetPublishedModuleCount(), 0)) return true;
            ReadyHandle = Runtime->OnInitialGenerationReady().AddLambda([this]()
            {
                ++ReadyNotifications;
                bObservedLatePublication = GEngine != nullptr && Runtime->HasEngineInitialization()
                    && Runtime->IsReady() && FAngelscriptEngine::TryGetCurrentEngine() == nullptr;
            });
            Test->AddInfo(FString::Printf(TEXT("InitialRecoverySetup Mode=%s State=%d Creates=%u Releases=%u ReadyNotifications=0 Legacy=0"), Mode(), int32(Runtime->GetState()), Runtime->GetNativeEngineCreateCount(), Runtime->GetNativeEngineReleaseCount()));
            if (bMissingRoot)
            {
                const FString SourceRoot = FPaths::GetPath(SourceFile);
                const FString ExistingParent = FPaths::GetPath(FPaths::GetPath(SourceRoot));
                if (!Test->TestTrue(TEXT("Only the isolated missing root's grandparent already exists"), IFileManager::Get().DirectoryExists(*ExistingParent)
                    && !IFileManager::Get().DirectoryExists(*FPaths::GetPath(SourceRoot)))
                    || !Test->TestTrue(TEXT("Save an unrelated sibling script before creating the configured root"),
                        FFileHelper::SaveStringToFile(TEXT("int UnrelatedSibling() { return 99; }\n"), *(ExistingParent / TEXT("Unrelated.as"))))) return true;
                Phase = EPhase::WaitForUnrelatedChange;
                Deadline = FPlatformTime::Seconds() + 0.5;
                return false;
            }
            if (!Write(41)) return true;
            Test->AddInfo(FString::Printf(TEXT("InitialRecoverySave Mode=%s ManualStartCalls=0 ManualReloadCalls=0"), Mode()));
            Phase = EPhase::WaitForPublication;
            Deadline = FPlatformTime::Seconds() + 8.0;
            return false;
        }
    };
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FRuntimeInitialSourceRecoveryTest,
    "Angelscript.UnitTest.Runtime.InitialSourceRecovery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

void FRuntimeInitialSourceRecoveryTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
    FString SourceFile, Mode;
    if (!GConfig || !GConfig->GetString(InitialSourceSection, TEXT("SourceFile"), SourceFile, GEngineIni) || SourceFile.IsEmpty()) return;
    GConfig->GetString(InitialSourceSection, TEXT("Mode"), Mode, GEngineIni);
    if (Mode == TEXT("empty")) { Names.Add(TEXT("FirstSavedFilePublishesOnThePreparedRuntime")); Commands.Add(Mode); }
    if (Mode == TEXT("failed")) { Names.Add(TEXT("CorrectedInitialSourceRetriesOnTheSameRuntime")); Commands.Add(Mode); }
    if (Mode == TEXT("missing")) { Names.Add(TEXT("CreatedMissingDirectoryPublishesOnTheSameRuntime")); Commands.Add(Mode); }
}

bool FRuntimeInitialSourceRecoveryTest::RunTest(const FString& Parameters)
{
    if (!TestTrue(TEXT("Explicit initial-source recovery mode"), Parameters == TEXT("empty") || Parameters == TEXT("failed") || Parameters == TEXT("missing"))) return false;
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FInitialSourceRecoveryCommand>(this, Parameters == TEXT("failed"), Parameters == TEXT("missing")));
    return true;
}
#endif
