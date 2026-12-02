#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptRuntimeModule.h"
#include "Core/AngelscriptSubsystem.h"
#include "Bindings/RuntimeAutomaticStartupProbe.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Components/ActorComponent.h"
#include "Editor.h"
#include "Editor/EditorEngine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationEditorCommon.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace
{
    constexpr int32 EditorInstanceSeed = 41;

    int32 ReadPIEInt(const UObject* Object, const TCHAR* Name)
    {
        const auto* Property = Object ? FindFProperty<FIntProperty>(Object->GetClass(), Name) : nullptr;
        return Property ? Property->GetPropertyValue_InContainer(Object) : MIN_int32;
    }
    bool WritePIEInt(UObject* Object, const TCHAR* Name, int32 Value)
    {
        const auto* Property = Object ? FindFProperty<FIntProperty>(Object->GetClass(), Name) : nullptr;
        if (!Property) return false;
        Property->SetPropertyValue_InContainer(Object, Value); return true;
    }
    struct FRuntimePIEState
    {
        TUniquePtr<FAngelscriptRuntime> OwnedRuntime;
        FAngelscriptRuntime* Runtime = nullptr;
        asIScriptEngine* InitialScriptEngine = nullptr;
        bool bUsesModuleRuntime = false;
        TStrongObjectPtr<UObject> Probe;
        TStrongObjectPtr<ULevelEditorPlaySettings> Settings;
        TWeakObjectPtr<UWorld> EditorWorld;
        TWeakObjectPtr<AActor> EditorActor;
        TWeakObjectPtr<UActorComponent> EditorComponent;
        TWeakObjectPtr<UWorld> PreviousWorld;
        TWeakObjectPtr<AActor> PreviousActor;
        TWeakObjectPtr<UActorComponent> PreviousComponent;
        TWeakObjectPtr<AActor> PlayingActor;
        TWeakObjectPtr<UActorComponent> PlayingComponent;
        UClass* ActorClass = nullptr;
        UClass* ComponentClass = nullptr;
        bool bOwnsPIE = false;
        int32 ReadProbe(const TCHAR* Name) const
        {
            UFunction* Function = Probe ? Probe->FindFunction(Name) : nullptr;
            if (!Function) return MIN_int32;
            struct FParameters { int32 ReturnValue = MIN_int32; } Parameters;
            Probe->ProcessEvent(Function, &Parameters); return Parameters.ReturnValue;
        }
        void Cleanup()
        {
            if (bOwnsPIE && GEditor)
            {
                GEditor->CancelRequestPlaySession();
                if (GEditor->PlayWorld) GEditor->EndPlayMap();
                bOwnsPIE = false;
            }
            PlayingActor.Reset(); PlayingComponent.Reset();
            if (AActor* Actor = EditorActor.Get())
            {
                if (UWorld* World = Actor->GetWorld()) World->EditorDestroyActor(Actor, false);
            }
            EditorActor.Reset(); EditorComponent.Reset(); Probe.Reset(); Settings.Reset();
            CollectGarbage(RF_NoFlags);
            if (OwnedRuntime) OwnedRuntime->Stop();
        }
        ~FRuntimePIEState() { Cleanup(); }
    };
    class FRuntimePIESessionsCommand final : public IAutomationLatentCommand
    {
    public:
        explicit FRuntimePIESessionsCommand(FAutomationTestBase* InTest) : Test(InTest) {}
        bool Update() override
        {
            if (Phase == EPhase::Setup) return Setup();
            if (!GEditor) return Fail(TEXT("Editor disappeared during PIE acceptance."));
            if (FPlatformTime::Seconds() > Deadline) return Fail(TEXT("PIE transition or lifecycle timed out."));
            if (Phase == EPhase::WaitStarted)
            {
                UWorld* World = GEditor->PlayWorld;
                if (!World || World->WorldType != EWorldType::PIE || !World->HasBegunPlay()) return false;
                for (TActorIterator<AActor> It(World, State->ActorClass); It; ++It) State->PlayingActor = *It;
                AActor* Actor = State->PlayingActor.Get(); if (!Actor) return Fail(TEXT("The editor map's script Actor was not duplicated into PIE."));
                State->PlayingComponent = Actor->GetComponentByClass(State->ComponentClass);
                UActorComponent* Component = State->PlayingComponent.Get(); if (!Component) return Fail(TEXT("The script Component was not duplicated into PIE."));
                if (!Check(World != State->EditorWorld.Get(), TEXT("PIE uses a different World from the editor"))
                    || !Check(Actor != State->EditorActor.Get(), TEXT("PIE uses a copied Actor"))
                    || !Check(Component != State->EditorComponent.Get(), TEXT("PIE uses a copied Component"))
                    || !Check(ReadPIEInt(Actor, TEXT("BeginCount")) == 1, TEXT("Actor BeginPlay executes once"))
                    || !Check(ReadPIEInt(Component, TEXT("BeginCount")) == 1, TEXT("Component BeginPlay executes once"))
                    || !Check(ReadPIEInt(Actor, TEXT("Seed")) == EditorInstanceSeed, TEXT("Each PIE session copies the editor Actor's instance override"))) return Fail(TEXT("PIE duplication or BeginPlay validation failed."));
                State->PreviousWorld = World; State->PreviousActor = Actor; State->PreviousComponent = Component;
                Phase = EPhase::WaitTick; return false;
            }
            if (Phase == EPhase::WaitTick)
            {
                AActor* Actor = State->PlayingActor.Get(); UActorComponent* Component = State->PlayingComponent.Get();
                if (!Actor || !Component) return Fail(TEXT("PIE objects disappeared before ticking."));
                if (ReadPIEInt(Actor, TEXT("TickCount")) <= 0 || ReadPIEInt(Component, TEXT("TickCount")) <= 0) return false;
                if (!Check(WritePIEInt(Actor, TEXT("Seed"), 99), TEXT("The PIE Actor has mutable script instance state"))
                    || !Check(ReadPIEInt(State->EditorActor.Get(), TEXT("Seed")) == EditorInstanceSeed, TEXT("PIE instance writes do not affect the editor Actor"))) return Fail(TEXT("PIE state isolation failed."));
                State->PlayingActor.Reset(); State->PlayingComponent.Reset();
                GEditor->RequestEndPlayMap(); Phase = EPhase::WaitEnded; Deadline = FPlatformTime::Seconds() + 45.0; return false;
            }
            if (Phase == EPhase::WaitEnded)
            {
                if (GEditor->PlayWorld || GEditor->IsPlaySessionRequestQueued()) return false;
                State->bOwnsPIE = false;
                for (const FWorldContext& Context : GEngine->GetWorldContexts())
                    if (Context.WorldType == EWorldType::PIE) return false;
                CollectGarbage(RF_NoFlags);
                if (!Check(!State->PreviousWorld.IsValid(), TEXT("Ended PIE World is released"))
                    || !Check(!State->PreviousActor.IsValid(), TEXT("Ended PIE Actor is released"))
                    || !Check(!State->PreviousComponent.IsValid(), TEXT("Ended PIE Component is released"))
                    || !Check(State->ReadProbe(TEXT("ActorBegins")) == Session, TEXT("Actor BeginPlay totals match the session count"))
                    || !Check(State->ReadProbe(TEXT("ActorEnds")) == Session, TEXT("Actor EndPlay totals match the session count"))
                    || !Check(State->ReadProbe(TEXT("ComponentBegins")) == Session, TEXT("Component BeginPlay totals match the session count"))
                    || !Check(State->ReadProbe(TEXT("ComponentEnds")) == Session, TEXT("Component EndPlay totals match the session count"))
                    || !Check(ReadPIEInt(State->EditorActor.Get(), TEXT("BeginCount")) == 0, TEXT("PIE never dispatches BeginPlay to the editor Actor"))
                    || !Check(ReadPIEInt(State->EditorComponent.Get(), TEXT("BeginCount")) == 0, TEXT("PIE never dispatches BeginPlay to the editor Component"))
                    || !Check(State->Runtime->IsReady() && State->Runtime->GetNativeEngineCreateCount() == 1
                        && State->Runtime->GetScriptEngine() == State->InitialScriptEngine, TEXT("Both PIE sessions share one live runtime generation and SDK"))
                    || !Check(!State->bUsesModuleRuntime || (FAngelscriptRuntimeModule::GetRuntime() == State->Runtime
                        && UAngelscriptSubsystem::Get() && UAngelscriptSubsystem::Get()->GetRuntime() == State->Runtime), TEXT("PIE preserves module and subsystem ownership"))
                    || !Check(FAngelscriptEngine::TryGetCurrentEngine() == nullptr, TEXT("PIE callbacks restore the current runtime scope"))) return Fail(TEXT("PIE teardown validation failed."));
                Test->AddInfo(FString::Printf(TEXT("RealPIESession=%d ActorBegin=%d ActorEnd=%d ComponentBegin=%d ComponentEnd=%d WorldsReleased=1 Owner=%s SDKCreates=%u SameSDK=%d"), Session,
                    State->ReadProbe(TEXT("ActorBegins")), State->ReadProbe(TEXT("ActorEnds")), State->ReadProbe(TEXT("ComponentBegins")), State->ReadProbe(TEXT("ComponentEnds")),
                    State->bUsesModuleRuntime ? TEXT("module") : TEXT("fixture"), State->Runtime->GetNativeEngineCreateCount(), State->Runtime->GetScriptEngine() == State->InitialScriptEngine));
                if (Session < 2) { StartSession(); return false; }
                State->Cleanup();
                if (State->bUsesModuleRuntime)
                {
                    Check(State->Runtime->IsReady() && State->Runtime->GetNativeEngineReleaseCount() == 0,
                        TEXT("PIE teardown leaves the borrowed module Runtime alive"));
                    Check(AngelscriptTest::MarkRuntimeAutomaticPIEComplete(State->Runtime), TEXT("The startup observer retains the completed module owner"));
                    Test->AddInfo(FString::Printf(TEXT("AutomaticPIEComplete SameRuntime=%d Creates=%u Releases=%u"),
                        FAngelscriptRuntimeModule::GetRuntime() == State->Runtime, State->Runtime->GetNativeEngineCreateCount(), State->Runtime->GetNativeEngineReleaseCount()));
                }
                else Check(State->Runtime->GetNativeEngineReleaseCount() == 1, TEXT("The runtime's SDK owner is released once after PIE acceptance"));
                return true;
            }
            return Fail(TEXT("Unexpected PIE acceptance phase."));
        }
    private:
        enum class EPhase { Setup, WaitStarted, WaitTick, WaitEnded };
        FAutomationTestBase* Test;
        TSharedRef<FRuntimePIEState> State = MakeShared<FRuntimePIEState>();
        EPhase Phase = EPhase::Setup;
        double Deadline = 0.0;
        int32 Session = 0;
        bool Check(bool bCondition, const TCHAR* Message) { return Test->TestTrue(Message, bCondition); }
        bool Fail(const TCHAR* Message) { Test->AddError(Message); State->Cleanup(); return true; }
        void StartSession()
        {
            ++Session; FRequestPlaySessionParams Params;
            Params.EditorPlaySettings = State->Settings.Get(); Params.GameModeOverride = AGameModeBase::StaticClass();
            Params.StartLocation = FVector(0.0, 0.0, 500.0); Params.bAllowOnlineSubsystem = false;
            State->bOwnsPIE = true; GEditor->RequestPlaySession(Params); GEditor->StartQueuedPlaySessionRequest();
            Phase = EPhase::WaitStarted; Deadline = FPlatformTime::Seconds() + 60.0;
        }
        bool Setup()
        {
            if (!GEditor || GEditor->PlayWorld || GEditor->IsPlaySessionRequestQueued()) return Fail(TEXT("PIE acceptance needs an idle editor."));
            GConfig->GetBool(TEXT("AngelscriptTest.RuntimeStartup"), TEXT("UseModuleRuntimeForPIE"), State->bUsesModuleRuntime, GEngineIni);
            if (State->bUsesModuleRuntime)
            {
                State->Runtime = FAngelscriptRuntimeModule::GetRuntime();
                const AngelscriptTest::FRuntimeStartupObservation Observation = AngelscriptTest::GetRuntimeStartupObservation();
                if (!Check(State->Runtime != nullptr, TEXT("The Runtime module owns automatic PIE startup"))
                    || !Check(Observation.bInstalled && Observation.bWaitedForHost && Observation.bHostSucceeded, TEXT("Automatic PIE observes real successful host phase completion"))
                    || !Check(Observation.bPublishedAtPostDefault && Observation.bPublishedBeforeEngineInit && Observation.bExpectedClassAvailable,
                        TEXT("The configured PIE types publish before the engine is initialized"))
                    || !Check(Observation.Runtime == State->Runtime && Observation.ScriptEngine == State->Runtime->GetScriptEngine(),
                        TEXT("PIE borrows the Runtime and SDK that published during startup"))
                    || !Check(UAngelscriptSubsystem::Get() && UAngelscriptSubsystem::Get()->GetRuntime() == State->Runtime,
                        TEXT("The engine subsystem borrows the same module Runtime"))) return Fail(TEXT("Automatic PIE startup ownership validation failed."));
                Test->AddInfo(FString::Printf(TEXT("AutomaticPIEStartup Owner=module BeforeEngineInit=1 SameRuntime=1 SDKCreates=%u"), State->Runtime->GetNativeEngineCreateCount()));
            }
            else
            {
                const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
                const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/pie") / Id);
                FString Code;
                const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("Angelscript"));
                if (!Plugin || !FFileHelper::LoadFileToString(Code, *(Plugin->GetBaseDir() / TEXT("Source/AngelscriptTest/Bindings/Fixtures/RuntimePIE.as"))))
                    return Fail(TEXT("Could not load the shared PIE script fixture."));
                if (!IFileManager::Get().MakeDirectory(*Root, true) || !FFileHelper::SaveStringToFile(Code, *(Root / TEXT("RuntimePIE.as")))) return Fail(TEXT("Could not write PIE script fixtures."));
                FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName = TEXT("/Script/AngelscriptPIE_") + Id;
                State->OwnedRuntime = MakeUnique<FAngelscriptRuntime>();
                State->Runtime = State->OwnedRuntime.Get();
                State->Runtime->Start(Request);
            }
            if (!State->Runtime->IsReady()) { Test->AddError(State->Runtime->GetDiagnostic()); return Fail(TEXT("PIE script runtime did not become ready.")); }
            State->InitialScriptEngine = State->Runtime->GetScriptEngine();
            if (!Check(State->InitialScriptEngine != nullptr && State->Runtime->HasEngineInitialization(), TEXT("The PIE Runtime has a live SDK and engine services"))) return Fail(TEXT("PIE runtime services are unavailable."));
            State->ActorClass = State->Runtime->FindScriptClass(TEXT("ARuntimePIEActor")); State->ComponentClass = State->Runtime->FindScriptClass(TEXT("URuntimePIEComponent"));
            UClass* ProbeClass = State->Runtime->FindScriptClass(TEXT("URuntimePIEProbe"));
            if (!State->ActorClass || !State->ComponentClass || !ProbeClass) return Fail(TEXT("PIE fixture classes were not published."));
            State->Probe.Reset(NewObject<UObject>(GetTransientPackage(), ProbeClass));
            if (!Check(State->ReadProbe(TEXT("StartupValue")) == 23, TEXT("The startup global initializer executes before PIE and class defaults"))
                || !Check(State->ReadProbe(TEXT("StartupLabelLength")) == 7 && State->ReadProbe(TEXT("StartupOriginX")) == 23,
                    TEXT("FString and FVector globals retain their initialized native values through automatic startup"))) return Fail(TEXT("PIE global initialization failed."));
            if (!Check(State->ReadProbe(TEXT("ActorBegins")) == 0 && State->ReadProbe(TEXT("ActorEnds")) == 0
                && State->ReadProbe(TEXT("ComponentBegins")) == 0 && State->ReadProbe(TEXT("ComponentEnds")) == 0,
                TEXT("A new runtime generation starts with zero lifecycle totals"))) return Fail(TEXT("PIE counter initialization failed."));
            UWorld* World = FAutomationEditorCommonUtils::CreateNewMap();
            if (!World || World->WorldType != EWorldType::Editor) return Fail(TEXT("Could not prepare a real editor map for PIE."));
            State->EditorWorld = World; World->GetWorldSettings()->DefaultGameMode = AGameModeBase::StaticClass();
            AActor* Actor = World->SpawnActor<AActor>(State->ActorClass, FTransform::Identity);
            if (!Actor) return Fail(TEXT("Could not place the script Actor in the editor map."));
            State->EditorActor = Actor;
            UActorComponent* Component = NewObject<UActorComponent>(Actor, State->ComponentClass, TEXT("ScriptPIEComponent"));
            Actor->AddInstanceComponent(Component); Component->RegisterComponent(); State->EditorComponent = Component;
            if (!Check(ReadPIEInt(Actor, TEXT("Seed")) == 17, TEXT("Editor Actor defaults execute before PIE"))) return Fail(TEXT("Editor fixture defaults failed."));
            if (!Check(WritePIEInt(Actor, TEXT("Seed"), EditorInstanceSeed), TEXT("The editor Actor stores an override distinct from its class default"))) return Fail(TEXT("Editor instance override failed."));
            World->GetOutermost()->SetDirtyFlag(false);
            State->Settings.Reset(NewObject<ULevelEditorPlaySettings>(GetTransientPackage(), NAME_None, RF_Transient));
            State->Settings->SetPlayNetMode(EPlayNetMode::PIE_Standalone); State->Settings->SetPlayNumberOfClients(1); State->Settings->SetRunUnderOneProcess(true);
            StartSession(); return false;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAngelscriptRuntimePIESessionsTest,
    "Angelscript.UnitTest.Runtime.PIE.RepeatedSessionsDispatchScriptLifecycleAndReleaseWorlds",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAngelscriptRuntimePIESessionsTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FRuntimePIESessionsCommand(this)); return true;
}
#endif
