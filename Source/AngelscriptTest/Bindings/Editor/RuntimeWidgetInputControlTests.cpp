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

#include "Input/Events.h"
#include "InputCoreTypes.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
namespace AngelscriptWidgetInputControlTests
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
                FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/widget-input-controls") / Id);
            if (!Test.TestTrue(TEXT("Write widget control source"),
                IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / TEXT("WidgetControl.as"))))) return nullptr;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASWidgetInputControl_") + Id;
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
            Instance->InitializeStandalone(FName(*(TEXT("ASWidgetInputControl_") + Id)), GetTransientPackage());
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
    TSharedPtr<SObjectWidget> MakeWrapper(FAutomationTestBase& Test, UUserWidget* Widget)
    {
        TSharedRef<SWidget> Slate = Widget->TakeWidget();
        if (!Test.TestEqual(TEXT("Real input Slate wrapper"), Slate->GetType(), FName(TEXT("SObjectWidget")))) return nullptr;
        return StaticCastSharedRef<SObjectWidget>(Slate);
    }

    bool Bool(UObject* Object, const TCHAR* Name)
    {
        const FBoolProperty* Property = Object ? FindFProperty<FBoolProperty>(Object->GetClass(), Name) : nullptr;
        return Property && Property->GetPropertyValue_InContainer(Object);
    }
    FName NameValue(UObject* Object, const TCHAR* Name)
    {
        const FNameProperty* Property = Object ? FindFProperty<FNameProperty>(Object->GetClass(), Name) : nullptr;
        return Property ? Property->GetPropertyValue_InContainer(Object) : NAME_None;
    }
    static const TCHAR* CounterNames[] = {TEXT("MouseDownCount"), TEXT("MouseUpCount"), TEXT("MouseMoveCount"),
        TEXT("MouseEnterCount"), TEXT("MouseLeaveCount"), TEXT("KeyDownCount"), TEXT("KeyUpCount")};
    FModifierKeysState Modifiers()
    {
        return FModifierKeysState(true, false, true, false, false, false, false, false, false);
    }
    FPointerEvent MakePointer()
    {
        TSet<FKey> Buttons;
        Buttons.Add(EKeys::LeftMouseButton);
        return FPointerEvent(3u, 7u, FVector2f(120.f, 80.f), FVector2f(110.f, 70.f), Buttons,
            EKeys::LeftMouseButton, 1.5f, Modifiers());
    }
    FKeyEvent MakeKey()
    {
        return FKeyEvent(EKeys::A, Modifiers(), 5u, true, 65u, 30u);
    }
    static constexpr const TCHAR* OriginalInputSource = TEXT(R"AS(
			UCLASS()
			class UCoverageInputEventWidget : UUserWidget
			{
				UPROPERTY()
				int MouseDownCount = 0;

				UPROPERTY()
				int MouseUpCount = 0;

				UPROPERTY()
				int MouseMoveCount = 0;

				UPROPERTY()
				int MouseEnterCount = 0;

				UPROPERTY()
				int MouseLeaveCount = 0;

				UPROPERTY()
				int KeyDownCount = 0;

				UPROPERTY()
				int KeyUpCount = 0;

				UFUNCTION(BlueprintOverride)
				FEventReply OnMouseButtonDown(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
				{
					MouseDownCount++;
					return FEventReply::Handled();
				}

				UFUNCTION(BlueprintOverride)
				FEventReply OnMouseButtonUp(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
				{
					MouseUpCount++;
					return FEventReply::Handled();
				}

				UFUNCTION(BlueprintOverride)
				FEventReply OnMouseMove(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
				{
					MouseMoveCount++;
					return FEventReply::Unhandled();
				}

				UFUNCTION(BlueprintOverride)
				void OnMouseEnter(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
				{
					MouseEnterCount++;
				}

				UFUNCTION(BlueprintOverride)
				void OnMouseLeave(const FPointerEvent& MouseEvent)
				{
					MouseLeaveCount++;
				}

				UFUNCTION(BlueprintOverride)
				FEventReply OnKeyDown(FGeometry MyGeometry, FKeyEvent InKeyEvent)
				{
					KeyDownCount++;
					return FEventReply::Handled();
				}

				UFUNCTION(BlueprintOverride)
				FEventReply OnKeyUp(FGeometry MyGeometry, FKeyEvent InKeyEvent)
				{
					KeyUpCount++;
					return FEventReply::Unhandled();
				}
			}
			)AS");
    static constexpr const TCHAR* ObservationSource = TEXT(R"AS(UCLASS()
class UWidgetInputObservation : UUserWidget
{
    UPROPERTY() int MouseDownCount = 0;
    UPROPERTY() int MouseUpCount = 0;
    UPROPERTY() int MouseMoveCount = 0;
    UPROPERTY() int MouseEnterCount = 0;
    UPROPERTY() int MouseLeaveCount = 0;
    UPROPERTY() int KeyDownCount = 0;
    UPROPERTY() int KeyUpCount = 0;
    UPROPERTY() int PointerIndex = -1;
    UPROPERTY() int PointerUser = -1;
    UPROPERTY() int KeyUser = -1;
    UPROPERTY() int Character = -1;
    UPROPERTY() int KeyCode = -1;
    UPROPERTY() bool PointerShift = false;
    UPROPERTY() bool PointerControl = false;
    UPROPERTY() bool KeyRepeat = false;
    UPROPERTY() bool KeyShift = false;
    UPROPERTY() bool KeyControl = false;
    UPROPERTY() float PointerX = 0.0f;
    UPROPERTY() float LastPointerX = 0.0f;
    UPROPERTY() float CursorDeltaX = 0.0f;
    UPROPERTY() float Wheel = 0.0f;
    UPROPERTY() float GeometryX = 0.0f;
    UPROPERTY() FName EffectingButton;
    UPROPERTY() FName KeyName;

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseButtonDown(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
    {
        MouseDownCount++;
        PointerIndex = int(MouseEvent.GetPointerIndex());
        PointerUser = int(MouseEvent.GetUserIndex());
        PointerShift = MouseEvent.IsShiftDown();
        PointerControl = MouseEvent.IsControlDown();
        PointerX = float(MouseEvent.GetScreenSpacePosition().X);
        LastPointerX = float(MouseEvent.GetLastScreenSpacePosition().X);
        CursorDeltaX = float(MouseEvent.GetCursorDelta().X);
        Wheel = MouseEvent.GetWheelDelta();
        GeometryX = float(MyGeometry.GetLocalSize().X);
        EffectingButton = MouseEvent.GetEffectingButton().GetKeyName();
        return FEventReply::Handled();
    }
    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseButtonUp(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
    { MouseUpCount++; return FEventReply::Handled(); }
    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseMove(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
    { MouseMoveCount++; return FEventReply::Unhandled(); }
    UFUNCTION(BlueprintOverride)
    void OnMouseEnter(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
    { MouseEnterCount++; }
    UFUNCTION(BlueprintOverride)
    void OnMouseLeave(const FPointerEvent& MouseEvent)
    { MouseLeaveCount++; }
    UFUNCTION(BlueprintOverride)
    FEventReply OnKeyDown(FGeometry MyGeometry, FKeyEvent InKeyEvent)
    {
        KeyDownCount++;
        KeyUser = int(InKeyEvent.GetUserIndex());
        Character = int(InKeyEvent.GetCharacter());
        KeyCode = int(InKeyEvent.GetKeyCode());
        KeyRepeat = InKeyEvent.IsRepeat();
        KeyShift = InKeyEvent.IsShiftDown();
        KeyControl = InKeyEvent.IsControlDown();
        KeyName = InKeyEvent.GetKey().GetKeyName();
        GeometryX = float(MyGeometry.GetLocalSize().X);
        return FEventReply::Handled();
    }
    UFUNCTION(BlueprintOverride)
    FEventReply OnKeyUp(FGeometry MyGeometry, FKeyEvent InKeyEvent)
    { KeyUpCount++; return FEventReply::Unhandled(); }
}
)AS");
TEST_CLASS_WITH_FLAGS(WidgetInputControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(NativeMouseAndKeyRepliesKeepAllSevenCallbacksIndependent)
    {
        FWidgetFixture Fixture;
        UClass* Class = Fixture.Load(*TestRunner, OriginalInputSource, TEXT("UCoverageInputEventWidget"));
        if (!Class) return;
        APlayerController* Controller = Fixture.AddPlayer(*TestRunner, 0);
        ASSERT_THAT(IsNotNull(Controller));
        TStrongObjectPtr<UUserWidget> First(CreateWidget<UUserWidget>(Controller, Class));
        TStrongObjectPtr<UUserWidget> Second(CreateWidget<UUserWidget>(Controller, Class));
        ASSERT_THAT(IsNotNull(First.Get()));
        ASSERT_THAT(IsNotNull(Second.Get()));
        TSharedPtr<SObjectWidget> FirstWrapper = MakeWrapper(*TestRunner, First.Get());
        TSharedPtr<SObjectWidget> SecondWrapper = MakeWrapper(*TestRunner, Second.Get());
        if (!FirstWrapper || !SecondWrapper) return;
        const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(320.f, 180.f), FSlateLayoutTransform());
        const FPointerEvent Pointer = MakePointer();
        const FKeyEvent Key = MakeKey();
        for (int32 Index = 0; Index != 2; ++Index)
        {
            TestRunner->TestTrue(TEXT("Native mouse down returns handled"), FirstWrapper->OnMouseButtonDown(Geometry, Pointer).IsEventHandled());
            TestRunner->TestTrue(TEXT("Native mouse up returns handled"), FirstWrapper->OnMouseButtonUp(Geometry, Pointer).IsEventHandled());
            TestRunner->TestFalse(TEXT("Native mouse move returns unhandled"), FirstWrapper->OnMouseMove(Geometry, Pointer).IsEventHandled());
            FirstWrapper->OnMouseEnter(Geometry, Pointer);
            FirstWrapper->OnMouseLeave(Pointer);
            TestRunner->TestTrue(TEXT("Native key down returns handled"), FirstWrapper->OnKeyDown(Geometry, Key).IsEventHandled());
            TestRunner->TestFalse(TEXT("Native key up returns unhandled"), FirstWrapper->OnKeyUp(Geometry, Key).IsEventHandled());
        }
        for (const TCHAR* Name : CounterNames)
        {
            TestRunner->TestEqual(*FString::Printf(TEXT("First callback %s twice"), Name), Int(First.Get(), Name), 2);
            TestRunner->TestEqual(*FString::Printf(TEXT("Second callback %s untouched"), Name), Int(Second.Get(), Name), 0);
        }
        TestRunner->TestTrue(TEXT("Second instance independently handles key down"), SecondWrapper->OnKeyDown(Geometry, Key).IsEventHandled());
        TestRunner->TestEqual(TEXT("Second key count is independent"), Int(Second.Get(), TEXT("KeyDownCount")), 1);
        TestRunner->TestEqual(TEXT("First key count stays unchanged"), Int(First.Get(), TEXT("KeyDownCount")), 2);
        TestRunner->AddInfo(TEXT("Widget input native replies: callbacks=7 firstCounts=2 secondUntouched=1 handled=mouseDown,mouseUp,keyDown unhandled=mouseMove,keyUp independentInstances=1"));
    }

    TEST_METHOD(SlateWrapperForwardsPointerKeyAndGeometryWithoutMutatingEvents)
    {
        FWidgetFixture Fixture;
        UClass* Class = Fixture.Load(*TestRunner, ObservationSource, TEXT("UWidgetInputObservation"));
        if (!Class) return;
        APlayerController* Controller = Fixture.AddPlayer(*TestRunner, 0);
        ASSERT_THAT(IsNotNull(Controller));
        TStrongObjectPtr<UUserWidget> Widget(CreateWidget<UUserWidget>(Controller, Class));
        ASSERT_THAT(IsNotNull(Widget.Get()));
        TSharedRef<SWidget> Slate = Widget->TakeWidget();
        TestRunner->TestEqual(TEXT("Actual native Slate object wrapper"), Slate->GetType(), FName(TEXT("SObjectWidget")));
        if (Slate->GetType() != FName(TEXT("SObjectWidget"))) return;
        TSharedRef<SObjectWidget> Wrapper = StaticCastSharedRef<SObjectWidget>(Slate);
        const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(320.f, 180.f), FSlateLayoutTransform());
        const FPointerEvent Pointer = MakePointer();
        const FKeyEvent Key = MakeKey();
        TestRunner->TestTrue(TEXT("Slate mouse down propagates handled reply"), Wrapper->OnMouseButtonDown(Geometry, Pointer).IsEventHandled());
        TestRunner->TestTrue(TEXT("Slate mouse up propagates handled reply"), Wrapper->OnMouseButtonUp(Geometry, Pointer).IsEventHandled());
        TestRunner->TestFalse(TEXT("Slate mouse move propagates unhandled reply"), Wrapper->OnMouseMove(Geometry, Pointer).IsEventHandled());
        Wrapper->OnMouseEnter(Geometry, Pointer);
        Wrapper->OnMouseLeave(Pointer);
        TestRunner->TestTrue(TEXT("Slate key down propagates handled reply"), Wrapper->OnKeyDown(Geometry, Key).IsEventHandled());
        TestRunner->TestFalse(TEXT("Slate key up preserves unhandled fallback"), Wrapper->OnKeyUp(Geometry, Key).IsEventHandled());
        for (const TCHAR* Name : CounterNames)
            TestRunner->TestEqual(*FString::Printf(TEXT("Slate dispatches %s once"), Name), Int(Widget.Get(), Name), 1);
        TestRunner->TestEqual(TEXT("Const pointer event index reaches script"), Int(Widget.Get(), TEXT("PointerIndex")), 7);
        TestRunner->TestEqual(TEXT("Pointer user reaches script"), Int(Widget.Get(), TEXT("PointerUser")), 3);
        TestRunner->TestEqual(TEXT("By-value key user reaches script"), Int(Widget.Get(), TEXT("KeyUser")), 5);
        TestRunner->TestEqual(TEXT("By-value key character reaches script"), Int(Widget.Get(), TEXT("Character")), 65);
        TestRunner->TestEqual(TEXT("By-value key code reaches script"), Int(Widget.Get(), TEXT("KeyCode")), 30);
        TestRunner->TestTrue(TEXT("Pointer shift and control flags reach script"), Bool(Widget.Get(), TEXT("PointerShift")) && Bool(Widget.Get(), TEXT("PointerControl")));
        TestRunner->TestTrue(TEXT("Key repeat, shift and control reach script"), Bool(Widget.Get(), TEXT("KeyRepeat")) && Bool(Widget.Get(), TEXT("KeyShift")) && Bool(Widget.Get(), TEXT("KeyControl")));
        TestRunner->TestTrue(TEXT("Pointer current position reaches script"), FMath::IsNearlyEqual(Number(Widget.Get(), TEXT("PointerX")), 120.0, 0.001));
        TestRunner->TestTrue(TEXT("Pointer previous position reaches script"), FMath::IsNearlyEqual(Number(Widget.Get(), TEXT("LastPointerX")), 110.0, 0.001));
        TestRunner->TestTrue(TEXT("Pointer delta reaches script"), FMath::IsNearlyEqual(Number(Widget.Get(), TEXT("CursorDeltaX")), 10.0, 0.001));
        TestRunner->TestTrue(TEXT("Pointer wheel reaches script"), FMath::IsNearlyEqual(Number(Widget.Get(), TEXT("Wheel")), 1.5, 0.001));
        TestRunner->TestTrue(TEXT("Copied geometry reaches script"), FMath::IsNearlyEqual(Number(Widget.Get(), TEXT("GeometryX")), 320.0, 0.001));
        TestRunner->TestEqual(TEXT("Effecting button identity reaches script"), NameValue(Widget.Get(), TEXT("EffectingButton")), EKeys::LeftMouseButton.GetFName());
        TestRunner->TestEqual(TEXT("Key identity reaches script"), NameValue(Widget.Get(), TEXT("KeyName")), EKeys::A.GetFName());
        TestRunner->TestTrue(TEXT("Native pointer remains unchanged"), Pointer.GetPointerIndex() == 7 && Pointer.GetUserIndex() == 3 && Pointer.GetScreenSpacePosition().X == 120.f && Pointer.GetLastScreenSpacePosition().X == 110.f && Pointer.IsShiftDown() && Pointer.IsControlDown());
        TestRunner->TestTrue(TEXT("Native key remains unchanged"), Key.GetUserIndex() == 5 && Key.GetKey() == EKeys::A && Key.GetCharacter() == 65 && Key.GetKeyCode() == 30 && Key.IsRepeat());
        Wrapper->ResetWidget();
        TestRunner->TestFalse(TEXT("Released Slate wrapper returns native default"), Wrapper->OnMouseButtonDown(Geometry, Pointer).IsEventHandled());
        TestRunner->TestFalse(TEXT("Released Slate key route returns native default"), Wrapper->OnKeyDown(Geometry, Key).IsEventHandled());
        TestRunner->AddInfo(TEXT("Widget input Slate parameters: callbacks=7 pointerIndex=7 pointerUser=3 keyUser=5 pointerX=120 deltaX=10 geometryX=320 key=A constEventsUnchanged=1 releasedReply=unhandled"));
    }

    TEST_METHOD(RetiringOneRuntimeLeavesOtherInputRoutesAndNativeDefaultsUsable)
    {
        FWidgetFixture FirstFixture;
        FWidgetFixture SecondFixture;
        UClass* FirstClass = FirstFixture.Load(*TestRunner, OriginalInputSource, TEXT("UCoverageInputEventWidget"));
        UClass* SecondClass = SecondFixture.Load(*TestRunner, OriginalInputSource, TEXT("UCoverageInputEventWidget"));
        if (!FirstClass || !SecondClass) return;
        APlayerController* Controller = FirstFixture.AddPlayer(*TestRunner, 0);
        ASSERT_THAT(IsNotNull(Controller));
        TStrongObjectPtr<UUserWidget> First(CreateWidget<UUserWidget>(Controller, FirstClass));
        TStrongObjectPtr<UUserWidget> Second(CreateWidget<UUserWidget>(Controller, SecondClass));
        ASSERT_THAT(IsNotNull(First.Get()));
        ASSERT_THAT(IsNotNull(Second.Get()));
        TSharedPtr<SObjectWidget> FirstWrapper = MakeWrapper(*TestRunner, First.Get());
        TSharedPtr<SObjectWidget> SecondWrapper = MakeWrapper(*TestRunner, Second.Get());
        if (!FirstWrapper || !SecondWrapper) return;
        const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(320.f, 180.f), FSlateLayoutTransform());
        const FPointerEvent Pointer = MakePointer();
        const FKeyEvent Key = MakeKey();
        TestRunner->TestTrue(TEXT("First live Runtime handles input"), FirstWrapper->OnMouseButtonDown(Geometry, Pointer).IsEventHandled());
        TestRunner->TestTrue(TEXT("Second live Runtime handles input"), SecondWrapper->OnKeyDown(Geometry, Key).IsEventHandled());
        FirstFixture.Runtime.Stop();
        TestRunner->TestNull(TEXT("Retired Runtime releases its SDK"), FirstFixture.Runtime.GetScriptEngine());
        TestRunner->TestFalse(TEXT("Retired mouse route returns safe default"), FirstWrapper->OnMouseButtonDown(Geometry, Pointer).IsEventHandled());
        TestRunner->TestFalse(TEXT("Retired key route returns safe default"), FirstWrapper->OnKeyDown(Geometry, Key).IsEventHandled());
        CollectGarbage(RF_NoFlags);
        TestRunner->TestTrue(TEXT("Surviving Runtime handles mouse after GC"), SecondWrapper->OnMouseButtonDown(Geometry, Pointer).IsEventHandled());
        TestRunner->TestTrue(TEXT("Surviving Runtime handles key after GC"), SecondWrapper->OnKeyDown(Geometry, Key).IsEventHandled());
        TestRunner->TestEqual(TEXT("Surviving mouse count remains owned"), Int(Second.Get(), TEXT("MouseDownCount")), 1);
        TestRunner->TestEqual(TEXT("Surviving key count remains owned"), Int(Second.Get(), TEXT("KeyDownCount")), 2);
        TestRunner->TestFalse(TEXT("Surviving unhandled reply remains distinct"), SecondWrapper->OnKeyUp(Geometry, Key).IsEventHandled());
        TestRunner->AddInfo(TEXT("Widget input Runtime isolation: runtimes=2 retiredReplies=unhandled GC=1 survivorMouse=1 survivorKey=2 survivorUnhandled=1"));
    }

};
}
#endif
