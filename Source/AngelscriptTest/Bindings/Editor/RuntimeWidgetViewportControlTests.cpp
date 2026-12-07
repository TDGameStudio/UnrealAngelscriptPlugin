#include "RuntimeWidgetViewportTestUtils.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"
#include "Widgets/SOverlay.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
namespace AngelscriptWidgetViewportTests
{
    static constexpr const TCHAR* OriginalClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageCreateWidgetTarget : UUserWidget
			{
			}
			)AS");
    static constexpr const TCHAR* OriginalHelpersSource = TEXT(R"AS(
			UUserWidget CreateViaBlueprintNamespace(const TSubclassOf<UUserWidget>& WidgetClass, APlayerController OwningPlayer)
			{
				return UWidgetBlueprintStatics::CreateWidget(WidgetClass, OwningPlayer);
			}

			void AddAndRemoveViaViewportMethods(UUserWidget Widget)
			{
				Widget.AddToViewport(7);
				Widget.RemoveFromViewport();
			}
			)AS");
    static constexpr const TCHAR* ControlSource = TEXT(R"AS(UCLASS()
class UViewportObservedWidget : UCoverageCreateWidgetTarget
{
    UPROPERTY() int InitializedCount = 0;
    UPROPERTY() int ConstructCount = 0;
    UPROPERTY() int DestructCount = 0;
    UFUNCTION(BlueprintOverride) void OnInitialized() { InitializedCount++; }
    UFUNCTION(BlueprintOverride) void Construct() { ConstructCount++; }
    UFUNCTION(BlueprintOverride) void Destruct() { DestructCount++; }
}
void AttachViewport(UUserWidget Widget, int ZOrder) { Widget.AddToViewport(ZOrder); }
void DetachViewport(UUserWidget Widget) { Widget.RemoveFromViewport(); }
UUserWidget CreateInvalidSubclass(UClass Class, APlayerController Owner)
{ return UWidgetBlueprintStatics::CreateWidget(Class, Owner); }
)AS");
    struct FViewportFixture
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FViewportRuntime Program;
        UClass* Class = nullptr;
        TSharedPtr<SOverlay> Overlay;
        TStrongObjectPtr<UGameInstance> Instance;
        TStrongObjectPtr<UGameViewportClient> Viewport;
        UWorld* World = nullptr;

        bool Load(FAutomationTestBase& Test)
        {
            if (!Program.Load(Test, OriginalClassSource, OriginalHelpersSource, ControlSource)) return false;
            Class = Program.Runtime.FindScriptClass(TEXT("UViewportObservedWidget"));
            return Test.TestNotNull(TEXT("Observed native viewport class"), Class);
        }

        bool CreateWorld(FAutomationTestBase& Test)
        {
            if (World) return true;
            if (!Test.TestNotNull(TEXT("Live native engine"), GEngine)) return false;
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASWidgetControl_") + Id)), GetTransientPackage());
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
            Overlay = SNew(SOverlay);
            Viewport->SetViewportOverlayWidget(nullptr, Overlay.ToSharedRef());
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

        ~FViewportFixture()
        {
            if (!World) return;
            if (UGameViewportSubsystem* Subsystem = UGameViewportSubsystem::Get())
                for (TObjectIterator<UUserWidget> It; It; ++It)
                    if (It->GetWorld() == World && Subsystem->IsWidgetAdded(*It)) Subsystem->RemoveWidget(*It);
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
    UUserWidget* Create(FAutomationTestBase& Test, FViewportRuntime& Program, UClass* Class,
        APlayerController* Controller, UObject* WorldContext)
    {
        asIScriptFunction* Function = ResolveOriginal(Test, Program, TEXT("UUserWidget CreateViaBlueprintNamespace(const TSubclassOf<UUserWidget>&, APlayerController)"));
        TSubclassOf<UObject> ClassArgument(Class);
        UUserWidget* Result = nullptr;
        Execute(Test, Program, Function, WorldContext,
            [&](asIScriptContext& Context)
            {
                return Test.TestEqual(TEXT("Pass native typed subclass by address"), Context.SetArgAddress(0, &ClassArgument), int(asSUCCESS))
                    && Test.TestEqual(TEXT("Pass exact owning player"), Context.SetArgObject(1, Controller), int(asSUCCESS));
            }, [&](asIScriptContext& Context) { Result = static_cast<UUserWidget*>(Context.GetReturnObject()); });
        return Result;
    }
    bool CallWidget(FAutomationTestBase& Test, FViewportRuntime& Program, const TCHAR* Name,
        UUserWidget* Widget, UObject* WorldContext, TOptional<int32> ZOrder = {})
    {
        static const TCHAR* One[] = {TEXT("UUserWidget")};
        static const TCHAR* Two[] = {TEXT("UUserWidget"), TEXT("int")};
        asIScriptFunction* Function = FindGlobal(Test, Program, Name, TEXT("void"),
            ZOrder.IsSet() ? MakeArrayView(Two) : MakeArrayView(One));
        return Execute(Test, Program, Function, WorldContext,
            [&](asIScriptContext& Context)
            {
                return Test.TestEqual(TEXT("Pass exact native widget"), Context.SetArgObject(0, Widget), int(asSUCCESS))
                    && (!ZOrder.IsSet() || Test.TestEqual(TEXT("Pass exact native viewport ZOrder"), Context.SetArgDWord(1, ZOrder.GetValue()), int(asSUCCESS)));
            }, [](asIScriptContext&) {});
    }
    bool ExactOverlayChild(FViewportFixture& Fixture, UUserWidget* Widget, int32 ZOrder)
    {
        if (!Fixture.Overlay || Fixture.Overlay->GetNumWidgets() != 1 || !Fixture.Overlay->HasSlotWithZOrder(ZOrder)) return false;
        TSharedRef<SWidget> Canvas = Fixture.Overlay->GetChildren()->GetChildAt(0);
        return Canvas->GetType() == FName(TEXT("SConstraintCanvas")) && Canvas->GetChildren()->Num() == 1
            && Canvas->GetChildren()->GetChildAt(0) == Widget->TakeWidget();
    }
TEST_CLASS_WITH_FLAGS(WidgetViewportControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(OriginalHelpersCreateOwnedWidgetAndRoundTripRealViewport)
    {
        FViewportFixture Fixture;
        if (!Fixture.Load(*TestRunner)) return;
        APlayerController* Controller = Fixture.AddPlayer(*TestRunner, 0);
        ASSERT_THAT(IsNotNull(Controller));
        TStrongObjectPtr<UUserWidget> Widget(Create(*TestRunner, Fixture.Program, Fixture.Class, Controller, Fixture.World));
        ASSERT_THAT(IsNotNull(Widget.Get()));
        TestRunner->TestTrue(TEXT("Script helper creates exact native AS class"), Widget->GetClass() == Fixture.Class);
        TestRunner->TestTrue(TEXT("Script creation retains exact native player"), Widget->GetOwningPlayer() == Controller);
        TestRunner->TestTrue(TEXT("Script creation retains exact native World"), Widget->GetWorld() == Fixture.World);
        TestRunner->TestEqual(TEXT("Real CreateWidget initializes once"), Int(Widget.Get(), TEXT("InitializedCount")), 1);
        UGameViewportSubsystem* Subsystem = UGameViewportSubsystem::Get();
        ASSERT_THAT(IsNotNull(Subsystem));
        int32 Added = 0, Removed = 0;
        bool ActualAttachment = false, ActualRemoval = false;
        const FDelegateHandle AddedHandle = Subsystem->OnWidgetAdded.AddLambda([&](UWidget* AddedWidget, ULocalPlayer* Player)
        {
            if (AddedWidget != Widget.Get()) return;
            ++Added;
            ActualAttachment = Player == nullptr && Subsystem->IsWidgetAdded(Widget.Get())
                && Subsystem->GetWidgetSlot(Widget.Get()).ZOrder == 7
                && ExactOverlayChild(Fixture, Widget.Get(), 17);
        });
        const FDelegateHandle RemovedHandle = Subsystem->OnWidgetRemoved.AddLambda([&](UWidget* RemovedWidget)
        {
            if (RemovedWidget != Widget.Get()) return;
            ++Removed;
            ActualRemoval = !Subsystem->IsWidgetAdded(Widget.Get()) && Fixture.Overlay->GetNumWidgets() == 0;
        });
        ON_SCOPE_EXIT { Subsystem->OnWidgetAdded.Remove(AddedHandle); Subsystem->OnWidgetRemoved.Remove(RemovedHandle); };
        if (!CallWidget(*TestRunner, Fixture.Program, TEXT("AddAndRemoveViaViewportMethods"), Widget.Get(), Fixture.World)) return;
        TestRunner->TestEqual(TEXT("Original script helper adds once"), Added, 1);
        TestRunner->TestEqual(TEXT("Original script helper removes once"), Removed, 1);
        TestRunner->TestTrue(TEXT("Observed native canvas, wrapper and ZOrder during original helper"), ActualAttachment);
        TestRunner->TestTrue(TEXT("Observed both subsystem and actual Overlay removal"), ActualRemoval);
        TestRunner->TestFalse(TEXT("Widget no longer belongs to viewport"), Widget->IsInViewport());
        TestRunner->TestEqual(TEXT("Real Slate creation dispatches Construct once"), Int(Widget.Get(), TEXT("ConstructCount")), 1);
        TestRunner->AddInfo(TEXT("Widget viewport original execution: exactClass=1 owner=1 world=1 initialized=1 added=1 removed=1 slotZ=7 overlayZ=17 exactCanvasChild=1 overlayEmpty=1"));
    }

    TEST_METHOD(SeparateWorldsKeepOverlayIdentityZOrderAndGcRootsIndependent)
    {
        FViewportFixture First;
        FViewportFixture Second;
        if (!First.Load(*TestRunner) || !Second.Load(*TestRunner)) return;
        APlayerController* FirstController = First.AddPlayer(*TestRunner, 0);
        APlayerController* SecondController = Second.AddPlayer(*TestRunner, 0);
        ASSERT_THAT(IsNotNull(FirstController));
        ASSERT_THAT(IsNotNull(SecondController));
        TStrongObjectPtr<UUserWidget> A(Create(*TestRunner, First.Program, First.Class, FirstController, Second.World));
        TStrongObjectPtr<UUserWidget> B(Create(*TestRunner, Second.Program, Second.Class, SecondController, First.World));
        ASSERT_THAT(IsNotNull(A.Get()));
        ASSERT_THAT(IsNotNull(B.Get()));
        TestRunner->TestTrue(TEXT("Explicit first player selects first World despite foreign ambient World"), A->GetWorld() == First.World && A->GetOwningPlayer() == FirstController);
        TestRunner->TestTrue(TEXT("Explicit second player selects second World despite foreign ambient World"), B->GetWorld() == Second.World && B->GetOwningPlayer() == SecondController);
        if (!CallWidget(*TestRunner, First.Program, TEXT("AttachViewport"), A.Get(), First.World, 3)
            || !CallWidget(*TestRunner, Second.Program, TEXT("AttachViewport"), B.Get(), Second.World, 9)) return;
        TestRunner->TestTrue(TEXT("First real Overlay owns exact widget at biased native ZOrder"), ExactOverlayChild(First, A.Get(), 13));
        TestRunner->TestTrue(TEXT("Second real Overlay owns exact widget at biased native ZOrder"), ExactOverlayChild(Second, B.Get(), 19));
        TWeakObjectPtr<UUserWidget> WeakA(A.Get());
        TWeakObjectPtr<UUserWidget> WeakB(B.Get());
        A.Reset(); B.Reset();
        CollectGarbage(RF_NoFlags);
        TestRunner->TestTrue(TEXT("Native viewport roots retain first script widget across GC"), WeakA.IsValid());
        TestRunner->TestTrue(TEXT("Native viewport roots retain second script widget across GC"), WeakB.IsValid());
        if (!WeakA.IsValid() || !WeakB.IsValid()) return;
        First.Program.Runtime.Stop();
        TestRunner->TestNull(TEXT("First Runtime releases its SDK"), First.Program.Runtime.GetScriptEngine());
        WeakA->RemoveFromParent();
        TestRunner->TestEqual(TEXT("Retired Widget still removes from native Overlay"), First.Overlay->GetNumWidgets(), 0);
        TestRunner->TestTrue(TEXT("Second Overlay and widget remain independent"), ExactOverlayChild(Second, WeakB.Get(), 19));
        if (!CallWidget(*TestRunner, Second.Program, TEXT("DetachViewport"), WeakB.Get(), Second.World)) return;
        TestRunner->TestEqual(TEXT("Surviving Runtime removes second native Overlay child"), Second.Overlay->GetNumWidgets(), 0);
        TestRunner->TestFalse(TEXT("Surviving widget no longer in viewport"), WeakB->IsInViewport());
        TestRunner->AddInfo(TEXT("Widget viewport isolation: worlds=2 explicitPlayerWins=1 overlayZ=13,19 exactChildren=1 nativeViewportGcRoots=1 retiredNativeRemoval=1 survivorScriptRemoval=1"));
    }

    TEST_METHOD(NullClassAndInvalidSubclassPreserveOverlayAndAllowLaterCreation)
    {
        FViewportFixture Fixture;
        if (!Fixture.Load(*TestRunner)) return;
        APlayerController* Controller = Fixture.AddPlayer(*TestRunner, 0);
        ASSERT_THAT(IsNotNull(Controller));
        UUserWidget* NullResult = Create(*TestRunner, Fixture.Program, nullptr, Controller, Fixture.World);
        TestRunner->TestNull(TEXT("Native CreateWidget null class returns null"), NullResult);
        TestRunner->TestEqual(TEXT("Null class preserves real Overlay"), Fixture.Overlay->GetNumWidgets(), 0);
        static const TCHAR* Types[] = {TEXT("UClass"), TEXT("APlayerController")};
        asIScriptFunction* Function = FindGlobal(*TestRunner, Fixture.Program, TEXT("CreateInvalidSubclass"), TEXT("UUserWidget"), MakeArrayView(Types));
        if (!Execute(*TestRunner, Fixture.Program, Function, Fixture.World,
            [&](asIScriptContext& Context)
            {
                return TestRunner->TestEqual(TEXT("Pass invalid native class"), Context.SetArgObject(0, AActor::StaticClass()), int(asSUCCESS))
                    && TestRunner->TestEqual(TEXT("Pass valid native player"), Context.SetArgObject(1, Controller), int(asSUCCESS));
            }, [](asIScriptContext&) {}, true)) return;
        TestRunner->TestEqual(TEXT("Subclass exception preserves real Overlay"), Fixture.Overlay->GetNumWidgets(), 0);
        TStrongObjectPtr<UUserWidget> Widget(Create(*TestRunner, Fixture.Program, Fixture.Class, Controller, Fixture.World));
        ASSERT_THAT(IsNotNull(Widget.Get()));
        TestRunner->TestEqual(TEXT("Later valid call initializes once"), Int(Widget.Get(), TEXT("InitializedCount")), 1);
        if (!CallWidget(*TestRunner, Fixture.Program, TEXT("AttachViewport"), Widget.Get(), Fixture.World, 4)) return;
        TestRunner->TestTrue(TEXT("Later valid call actually attaches exact Slate child"), ExactOverlayChild(Fixture, Widget.Get(), 14));
        if (!CallWidget(*TestRunner, Fixture.Program, TEXT("DetachViewport"), Widget.Get(), Fixture.World)) return;
        TestRunner->TestEqual(TEXT("Later valid removal empties real Overlay"), Fixture.Overlay->GetNumWidgets(), 0);
        TestRunner->AddInfo(TEXT("Widget viewport error paths: nullClass=1 invalidSubclassException=1 overlayPreserved=1 laterCreation=1 initialized=1 attachRemove=1"));
    }

};
}
#endif
