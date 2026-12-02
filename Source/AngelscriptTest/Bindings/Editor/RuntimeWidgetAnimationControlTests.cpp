#include "CQTest.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Layout/Geometry.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Slate/SObjectWidget.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "WidgetBlueprint.h"

#include "Animation/WidgetAnimation.h"
#include "Animation/WidgetAnimationHandle.h"
#include "Animation/WidgetAnimationState.h"
#include "MovieScene.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Tracks/MovieSceneFloatTrack.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
namespace AngelscriptWidgetAnimationControlTests
{
    struct FWidgetFixture
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        TStrongObjectPtr<UGameViewportClient> Viewport;
        UWorld* World = nullptr;

        UClass* Load(FAutomationTestBase& Test, const TCHAR* Source, const TCHAR* ClassName)
        {
            const FString Root = FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/widget-animation-controls") / Id);
            if (!Test.TestTrue(TEXT("Write widget control source"),
                IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / TEXT("WidgetControl.as"))))) return nullptr;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASWidgetAnimation_") + Id;
            Runtime.Start(Request);
            if (!Test.TestTrue(*Runtime.GetDiagnostic(), Runtime.IsReady())) return nullptr;
            UClass* Class = Runtime.FindScriptClass(ClassName);
            Test.TestNotNull(TEXT("Widget control class published"), Class);
            return Class;
        }

        bool CreateWorld(FAutomationTestBase& Test)
        {
            if (World) return true;
            if (!Test.TestNotNull(TEXT("Live native engine"), GEngine)) return false;
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASWidgetAnimation_") + Id)), GetTransientPackage());
            World = Instance->GetWorld();
            FWorldContext* Context = Instance->GetWorldContext();
            if (!Test.TestNotNull(TEXT("Widget World"), World)
                || !Test.TestNotNull(TEXT("Widget World context"), Context)) return false;
            UClass* ViewportClass = GEngine->GameViewportClientClass
                ? GEngine->GameViewportClientClass.Get() : UGameViewportClient::StaticClass();
            Viewport.Reset(NewObject<UGameViewportClient>(GEngine, ViewportClass));
            FURL URL;
            URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if (!Test.TestTrue(TEXT("Set native widget World game mode"), World->SetGameMode(URL))) return false;
            World->InitializeActorsForPlay(URL);
            if (!Test.TestTrue(TEXT("Native widget World actors initialized"), World->AreActorsInitialized())) return false;
            Viewport->Init(*Context, Instance.Get(), false);
            Context->GameViewport = Viewport.Get();
            return true;
        }

        APlayerController* AddPlayer(FAutomationTestBase& Test, int32 ControllerId)
        {
            if (!CreateWorld(Test)) return nullptr;
            FString Error;
            ULocalPlayer* Player = Instance->CreateLocalPlayer(ControllerId, Error, false);
            if (!Test.TestNotNull(TEXT("Native LocalPlayer"), Player)
                || !Test.TestTrue(*Error, Error.IsEmpty())) return nullptr;
            APlayerController* Controller = World->SpawnActor<APlayerController>();
            if (!Test.TestNotNull(TEXT("Native PlayerController"), Controller)) return nullptr;
            // SetPlayer notifies Enhanced Input; provide a real input object first.
            Controller->PlayerInput = NewObject<UEnhancedPlayerInput>(Controller);
            Controller->SetPlayer(Player);
            if (!Test.TestTrue(TEXT("Controller has its LocalPlayer"), Controller->GetLocalPlayer() == Player)) return nullptr;
            if (!Test.TestTrue(TEXT("Controller registered in native World"), Player->GetPlayerController(World) == Controller)
                || !Test.TestTrue(TEXT("Native player context valid"), FLocalPlayerContext(Controller).IsValid())) return nullptr;
            return Controller;
        }

        ~FWidgetFixture()
        {
            if (!World) return;
            World->BeginTearingDown();
            if (Instance) Instance->Shutdown();
            if (Instance && Instance->GetWorldContext()) Instance->GetWorldContext()->GameViewport = nullptr;
            GEngine->ShutdownWorldNetDriver(World);
            World->DestroyWorld(false);
            GEngine->DestroyWorldContext(World);
        }
    };

    int32 Int(UObject* Object, const TCHAR* Name)
    {
        const FIntProperty* Property = Object ? FindFProperty<FIntProperty>(Object->GetClass(), Name) : nullptr;
        return Property ? Property->GetPropertyValue_InContainer(Object) : MIN_int32;
    }
    double Number(UObject* Object, const TCHAR* Name)
    {
        const FDoubleProperty* Property = Object ? FindFProperty<FDoubleProperty>(Object->GetClass(), Name) : nullptr;
        return Property ? Property->GetPropertyValue_InContainer(Object) : -1.0;
    }
    UObject* ObjectValue(UObject* Object, const TCHAR* Name)
    {
        const FObjectPropertyBase* Property = Object ? FindFProperty<FObjectPropertyBase>(Object->GetClass(), Name) : nullptr;
        return Property ? Property->GetObjectPropertyValue_InContainer(Object) : nullptr;
    }
    static constexpr const TCHAR* AnimationSource = TEXT(R"AS(
UCLASS()
class UWidgetAnimationControl : UUserWidget
{
    UPROPERTY() int StartedCount = 0;
    UPROPERTY() int FinishedCount = 0;
    UPROPERTY() UWidgetAnimation ExpectedAnimation;
    UPROPERTY() UWidgetAnimation LastStartedAnimation;
    UPROPERTY() UWidgetAnimation LastFinishedAnimation;
    UFUNCTION(BlueprintOverride)
    void OnAnimationStarted(const UWidgetAnimation Animation)
    {
        StartedCount++;
        if (Animation == ExpectedAnimation)
            LastStartedAnimation = ExpectedAnimation;
    }
    UFUNCTION(BlueprintOverride)
    void OnAnimationFinished(const UWidgetAnimation Animation)
    {
        FinishedCount++;
        if (Animation == ExpectedAnimation)
            LastFinishedAnimation = ExpectedAnimation;
    }
}
)AS");

    bool SetExpectedAnimation(FAutomationTestBase& Test, UUserWidget* Widget, UWidgetAnimation* Animation)
    {
        const FObjectProperty* Property = FindFProperty<FObjectProperty>(Widget->GetClass(), TEXT("ExpectedAnimation"));
        if (!Test.TestNotNull(TEXT("Native expected animation property"), Property)) return false;
        Property->SetObjectPropertyValue_InContainer(Widget, Animation);
        return Test.TestNull(TEXT("Started animation is unset before native dispatch"), ObjectValue(Widget, TEXT("LastStartedAnimation")))
            && Test.TestNull(TEXT("Finished animation is unset before native dispatch"), ObjectValue(Widget, TEXT("LastFinishedAnimation")));
    }

    UWidgetAnimation* MakeAnimation(FAutomationTestBase& Test, UUserWidget* Widget, UWidget* Target = nullptr)
    {
        UWidgetAnimation* Animation = NewObject<UWidgetAnimation>(Widget);
        if (!Test.TestNotNull(TEXT("Native playable widget animation"), Animation)) return nullptr;
        Animation->MovieScene = NewObject<UMovieScene>(Animation);
        UMovieScene* Scene = Animation->MovieScene;
        if (!Test.TestNotNull(TEXT("Native animation MovieScene"), Scene)) return nullptr;
        Scene->SetTickResolutionDirectly(FFrameRate(1000, 1));
        Scene->SetDisplayRate(FFrameRate(1000, 1));
        Scene->SetPlaybackRange(FFrameNumber(0), 1000);
        // Use the engine's blocking evaluation mode for deterministic headless stepping.
        Animation->SetSequenceFlags(EMovieSceneSequenceFlags::BlockingEvaluation);
        if (Target)
        {
            const FGuid Binding = Scene->AddPossessable(Target->GetName(), Target->GetClass());
            Animation->BindPossessableObject(Binding, *Target, Widget);
            UMovieSceneFloatTrack* Track = Scene->AddTrack<UMovieSceneFloatTrack>(Binding);
            if (!Test.TestNotNull(TEXT("Native RenderOpacity float track"), Track)) return nullptr;
            Track->SetPropertyNameAndPath(TEXT("RenderOpacity"), TEXT("RenderOpacity"));
            UMovieSceneFloatSection* Section = Cast<UMovieSceneFloatSection>(Track->CreateNewSection());
            if (!Test.TestNotNull(TEXT("Native float animation section"), Section)) return nullptr;
            Section->SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(1001)));
            Section->GetChannel().AddLinearKey(FFrameNumber(0), 0.f);
            Section->GetChannel().AddLinearKey(FFrameNumber(1000), 1.f);
            Track->AddSection(*Section);
        }
        return Animation;
    }
TEST_CLASS_WITH_FLAGS(WidgetAnimationControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(NativePlayStopDispatchesExactAnimationAndKeepsWidgetsIndependent)
    {
        FWidgetFixture Fixture;
        UClass* Class = Fixture.Load(*TestRunner, AnimationSource, TEXT("UWidgetAnimationControl"));
        if (!Class) return;
        APlayerController* Controller = Fixture.AddPlayer(*TestRunner, 0);
        ASSERT_THAT(IsNotNull(Controller));
        TStrongObjectPtr<UUserWidget> First(CreateWidget<UUserWidget>(Controller, Class));
        TStrongObjectPtr<UUserWidget> Second(CreateWidget<UUserWidget>(Controller, Class));
        ASSERT_THAT(IsNotNull(First.Get()));
        ASSERT_THAT(IsNotNull(Second.Get()));
        TStrongObjectPtr<UWidgetAnimation> Animation(MakeAnimation(*TestRunner, First.Get()));
        ASSERT_THAT(IsNotNull(Animation.Get()));
        if (!SetExpectedAnimation(*TestRunner, First.Get(), Animation.Get())) return;
        First->PlayAnimation(Animation.Get());
        TestRunner->TestTrue(TEXT("First native animation is playing"), First->IsAnimationPlaying(Animation.Get()));
        TestRunner->TestEqual(TEXT("First native play dispatched script"), Int(First.Get(), TEXT("StartedCount")), 1);
        TestRunner->TestTrue(TEXT("Const animation argument retains exact identity"), ObjectValue(First.Get(), TEXT("LastStartedAnimation")) == Animation.Get());
        TestRunner->TestEqual(TEXT("Second instance has no first callback"), Int(Second.Get(), TEXT("StartedCount")), 0);
        if (!SetExpectedAnimation(*TestRunner, Second.Get(), Animation.Get())) return;
        Second->PlayAnimation(Animation.Get());
        TestRunner->TestEqual(TEXT("Second shared animation has independent callback"), Int(Second.Get(), TEXT("StartedCount")), 1);
        TestRunner->TestTrue(TEXT("Second native play uses exact shared animation"), ObjectValue(Second.Get(), TEXT("LastStartedAnimation")) == Animation.Get());
        First->StopAnimation(Animation.Get());
        TestRunner->TestEqual(TEXT("Native stop dispatched finish once"), Int(First.Get(), TEXT("FinishedCount")), 1);
        TestRunner->TestTrue(TEXT("Finish retains exact const animation"), ObjectValue(First.Get(), TEXT("LastFinishedAnimation")) == Animation.Get());
        TestRunner->TestFalse(TEXT("First stopped"), First->IsAnimationPlaying(Animation.Get()));
        TestRunner->TestTrue(TEXT("Second still plays"), Second->IsAnimationPlaying(Animation.Get()));
        TestRunner->TestEqual(TEXT("Second has no foreign finish"), Int(Second.Get(), TEXT("FinishedCount")), 0);
        First->StopAnimation(Animation.Get());
        TestRunner->TestEqual(TEXT("Repeated native stop does not redispatch finish"), Int(First.Get(), TEXT("FinishedCount")), 1);
        Second->StopAnimation(Animation.Get());
        TestRunner->TestEqual(TEXT("Second stop dispatched only its own finish"), Int(Second.Get(), TEXT("FinishedCount")), 1);
        TestRunner->AddInfo(TEXT("Widget animation native dispatch: started=1,1 finished=1,1 exactAnimation=1 repeatedStop=1 independentWidgets=1"));
    }

    TEST_METHOD(NativeFloatTrackAdvancesAndRestoresThroughCompletion)
    {
        FWidgetFixture Fixture;
        UClass* Class = Fixture.Load(*TestRunner, AnimationSource, TEXT("UWidgetAnimationControl"));
        if (!Class) return;
        APlayerController* Controller = Fixture.AddPlayer(*TestRunner, 0);
        ASSERT_THAT(IsNotNull(Controller));
        TStrongObjectPtr<UUserWidget> Widget(CreateWidget<UUserWidget>(Controller, Class));
        ASSERT_THAT(IsNotNull(Widget.Get()));
        UTextBlock* Target = Widget->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("AnimatedText"));
        ASSERT_THAT(IsNotNull(Target));
        Widget->WidgetTree->RootWidget = Target;
        Target->SetRenderOpacity(0.8f);
        TStrongObjectPtr<UWidgetAnimation> Animation(MakeAnimation(*TestRunner, Widget.Get(), Target));
        ASSERT_THAT(IsNotNull(Animation.Get()));
        if (!SetExpectedAnimation(*TestRunner, Widget.Get(), Animation.Get())) return;
        FWidgetAnimationHandle Handle = Widget->PlayAnimation(Animation.Get(), 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, true);
        TSharedPtr<FWidgetAnimationState> State = Handle.PinAnimationState();
        ASSERT_THAT(IsTrue(State.IsValid()));
        TestRunner->TestEqual(TEXT("Real playback dispatched start"), Int(Widget.Get(), TEXT("StartedCount")), 1);
        State->Tick(0.25f);
        const float FirstOpacity = Target->GetRenderOpacity();
        const float FirstTime = Widget->GetAnimationCurrentTime(Animation.Get());
        TestRunner->TestTrue(TEXT("Native MovieScene evaluated quarter opacity"), FMath::IsNearlyEqual(FirstOpacity, 0.25f, 0.02f));
        TestRunner->TestTrue(TEXT("Native animation time advanced by a quarter"), FMath::IsNearlyEqual(FirstTime, 0.25f, 0.02f));
        State->Tick(0.5f);
        const float SecondOpacity = Target->GetRenderOpacity();
        TestRunner->TestTrue(TEXT("Native float track evaluated three quarters"), FMath::IsNearlyEqual(SecondOpacity, 0.75f, 0.02f));
        TestRunner->TestEqual(TEXT("Not finished before playback range ends"), Int(Widget.Get(), TEXT("FinishedCount")), 0);
        State->Tick(0.5f);
        TestRunner->TestFalse(TEXT("Playback naturally completed"), Widget->IsAnimationPlaying(Animation.Get()));
        TestRunner->TestEqual(TEXT("Natural completion dispatched finish"), Int(Widget.Get(), TEXT("FinishedCount")), 1);
        TestRunner->TestTrue(TEXT("Natural completion retained exact animation"), ObjectValue(Widget.Get(), TEXT("LastFinishedAnimation")) == Animation.Get());
        TestRunner->TestTrue(TEXT("Preanimated opacity restored on completion"), FMath::IsNearlyEqual(Target->GetRenderOpacity(), 0.8f, 0.001f));
        State->Tick(0.5f);
        TestRunner->TestEqual(TEXT("Finished animation cannot redispatch on later ticks"), Int(Widget.Get(), TEXT("FinishedCount")), 1);
        TestRunner->AddInfo(FString::Printf(TEXT("Widget animation native playback: quarter=%.3f threeQuarters=%.3f time=%.3f completed=1 restored=1 finishOnce=1"), FirstOpacity, SecondOpacity, FirstTime));
    }

    TEST_METHOD(RuntimeRetirementAndGCLeaveOtherNativePlaybackUsable)
    {
        FWidgetFixture FirstFixture;
        FWidgetFixture SecondFixture;
        UClass* FirstClass = FirstFixture.Load(*TestRunner, AnimationSource, TEXT("UWidgetAnimationControl"));
        UClass* SecondClass = SecondFixture.Load(*TestRunner, AnimationSource, TEXT("UWidgetAnimationControl"));
        if (!FirstClass || !SecondClass) return;
        APlayerController* Controller = FirstFixture.AddPlayer(*TestRunner, 0);
        ASSERT_THAT(IsNotNull(Controller));
        TStrongObjectPtr<UUserWidget> First(CreateWidget<UUserWidget>(Controller, FirstClass));
        TStrongObjectPtr<UUserWidget> Second(CreateWidget<UUserWidget>(Controller, SecondClass));
        ASSERT_THAT(IsNotNull(First.Get()));
        ASSERT_THAT(IsNotNull(Second.Get()));
        TStrongObjectPtr<UWidgetAnimation> FirstAnimation(MakeAnimation(*TestRunner, First.Get()));
        TStrongObjectPtr<UWidgetAnimation> SecondAnimation(MakeAnimation(*TestRunner, Second.Get()));
        ASSERT_THAT(IsNotNull(FirstAnimation.Get()));
        ASSERT_THAT(IsNotNull(SecondAnimation.Get()));
        if (!SetExpectedAnimation(*TestRunner, First.Get(), FirstAnimation.Get())) return;
        First->PlayAnimation(FirstAnimation.Get());
        if (!SetExpectedAnimation(*TestRunner, Second.Get(), SecondAnimation.Get())) return;
        FWidgetAnimationHandle Handle = Second->PlayAnimation(SecondAnimation.Get());
        TSharedPtr<FWidgetAnimationState> State = Handle.PinAnimationState();
        ASSERT_THAT(IsTrue(State.IsValid()));
        TestRunner->TestEqual(TEXT("First Runtime receives its start"), Int(First.Get(), TEXT("StartedCount")), 1);
        TestRunner->TestEqual(TEXT("Second Runtime receives its start"), Int(Second.Get(), TEXT("StartedCount")), 1);
        TWeakObjectPtr<UWidgetAnimation> RetainedAnimation(SecondAnimation.Get());
        SecondAnimation.Reset();
        CollectGarbage(RF_NoFlags);
        TestRunner->TestTrue(TEXT("Native playing state and script property retain animation across GC"), RetainedAnimation.IsValid());
        TestRunner->TestTrue(TEXT("Exact script animation reference survives GC"), ObjectValue(Second.Get(), TEXT("LastStartedAnimation")) == RetainedAnimation.Get());
        FirstFixture.Runtime.Stop();
        TestRunner->TestNull(TEXT("First Runtime releases its SDK"), FirstFixture.Runtime.GetScriptEngine());
        First->StopAnimation(FirstAnimation.Get());
        TestRunner->TestFalse(TEXT("Retired Runtime native animation can be stopped safely"), First->IsAnimationPlaying(FirstAnimation.Get()));
        State->Tick(0.25f);
        TestRunner->TestTrue(TEXT("Other Runtime native time advances after retirement"), FMath::IsNearlyEqual(Second->GetAnimationCurrentTime(RetainedAnimation.Get()), 0.25f, 0.02f));
        TestRunner->TestTrue(TEXT("Other Runtime still owns its exact started animation"), ObjectValue(Second.Get(), TEXT("LastStartedAnimation")) == RetainedAnimation.Get());
        Second->StopAnimation(RetainedAnimation.Get());
        TestRunner->TestEqual(TEXT("Surviving Runtime receives its native finish"), Int(Second.Get(), TEXT("FinishedCount")), 1);
        TestRunner->TestTrue(TEXT("Surviving Runtime exact finish argument"), ObjectValue(Second.Get(), TEXT("LastFinishedAnimation")) == RetainedAnimation.Get());
        TestRunner->AddInfo(TEXT("Widget animation Runtime isolation: runtimes=2 retainedAcrossGC=1 retiredStopSafe=1 survivorTime=0.250 survivorFinish=1"));
    }

};
}
#endif
