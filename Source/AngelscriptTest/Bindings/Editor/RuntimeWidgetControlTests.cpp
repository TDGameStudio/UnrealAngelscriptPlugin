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

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
namespace AngelscriptWidgetControlTests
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
                FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/widget-controls") / Id);
            if (!Test.TestTrue(TEXT("Write widget control source"),
                IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / TEXT("WidgetControl.as"))))) return nullptr;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASWidgetControl_") + Id;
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
    static constexpr const TCHAR* InitializedSource = TEXT(R"AS(
UCLASS()
class UInitializedWidgetControl : UUserWidget
{
    UPROPERTY() int InitializedCount = 0;
    UFUNCTION(BlueprintOverride) void OnInitialized() { InitializedCount++; }
}
)AS");

TEST_CLASS_WITH_FLAGS(WidgetControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(PlayerContextInitializesOnceAndKeepsOwnersSeparate)
    {
        FWidgetFixture Fixture;
        UClass* Class = Fixture.Load(*TestRunner, InitializedSource, TEXT("UInitializedWidgetControl"));
        if (!Class) return;
        APlayerController* FirstController = Fixture.AddPlayer(*TestRunner, 0);
        APlayerController* SecondController = Fixture.AddPlayer(*TestRunner, 1);
        ASSERT_THAT(IsNotNull(FirstController));
        ASSERT_THAT(IsNotNull(SecondController));
        TStrongObjectPtr<UUserWidget> First(CreateWidget<UUserWidget>(FirstController, Class));
        TStrongObjectPtr<UUserWidget> Second(CreateWidget<UUserWidget>(SecondController, Class));
        ASSERT_THAT(IsNotNull(First.Get()));
        ASSERT_THAT(IsNotNull(Second.Get()));
        TestRunner->TestEqual(TEXT("First native CreateWidget dispatched initialization"), Int(First.Get(), TEXT("InitializedCount")), 1);
        TestRunner->TestEqual(TEXT("Second native CreateWidget dispatched initialization"), Int(Second.Get(), TEXT("InitializedCount")), 1);
        TestRunner->TestTrue(TEXT("First owning controller"), First->GetOwningPlayer() == FirstController);
        TestRunner->TestTrue(TEXT("Second owning controller"), Second->GetOwningPlayer() == SecondController);
        TestRunner->TestTrue(TEXT("Players have separate contexts"), First->GetOwningLocalPlayer() != Second->GetOwningLocalPlayer());
        TestRunner->TestFalse(TEXT("First reinitialization is idempotent"), First->Initialize());
        TestRunner->TestFalse(TEXT("Second reinitialization is idempotent"), Second->Initialize());
        TestRunner->TestEqual(TEXT("First initialized only once"), Int(First.Get(), TEXT("InitializedCount")), 1);
        TestRunner->TestEqual(TEXT("Second initialized only once"), Int(Second.Get(), TEXT("InitializedCount")), 1);
        TestRunner->AddInfo(TEXT("Widget player-context initialization: owners=2 callbacks=1,1 repeatedInitialize=0,0"));
    }

    TEST_METHOD(NoPlayerContextAndDesignTimeRespectNativeInitializationGate)
    {
        FWidgetFixture Fixture;
        UClass* Class = Fixture.Load(*TestRunner, InitializedSource, TEXT("UInitializedWidgetControl"));
        if (!Class) return;
        APlayerController* Controller = Fixture.AddPlayer(*TestRunner, 0);
        ASSERT_THAT(IsNotNull(Controller));
        TStrongObjectPtr<UUserWidget> NoContext(NewObject<UUserWidget>(Fixture.Instance.Get(), Class));
        TestRunner->TestTrue(TEXT("Initialize without player creates native widget state"), NoContext->Initialize());
        TestRunner->TestEqual(TEXT("No player context does not dispatch initialized"), Int(NoContext.Get(), TEXT("InitializedCount")), 0);
        NoContext->SetPlayerContext(FLocalPlayerContext(Controller));
        TestRunner->TestFalse(TEXT("Adding a player does not reinitialize an initialized widget"), NoContext->Initialize());
        TestRunner->TestEqual(TEXT("No retroactive initialized callback"), Int(NoContext.Get(), TEXT("InitializedCount")), 0);
        TStrongObjectPtr<UUserWidget> Designer(NewObject<UUserWidget>(Fixture.Instance.Get(), Class));
        Designer->SetPlayerContext(FLocalPlayerContext(Controller));
        Designer->SetDesignerFlags(EWidgetDesignFlags::Designing);
        TestRunner->TestTrue(TEXT("Design-time native initialization succeeds"), Designer->Initialize());
        TestRunner->TestEqual(TEXT("Design-time widget does not dispatch runtime initialized"), Int(Designer.Get(), TEXT("InitializedCount")), 0);
        TestRunner->AddInfo(TEXT("Widget native initialized gate: noContext=0 lateContext=0 designTime=0"));
    }

    TEST_METHOD(BlueprintTreeBindsInheritedPropertiesBeforeCallbacksAndSurvivesGC)
    {
        FWidgetFixture Fixture;
        UClass* Class = Fixture.Load(*TestRunner, TEXT(R"AS(
UCLASS()
class UBoundWidgetControl : UUserWidget
{
    UPROPERTY(BindWidget) UTextBlock ScoreText;
    UPROPERTY(BindWidget) UProgressBar HealthBar;
    UPROPERTY(BindWidget) UButton RestartButton;
    UPROPERTY() int InitializedCount = 0;
    UPROPERTY() int InitializedBindingMask = 0;
    UPROPERTY() int ConstructCount = 0;
    UPROPERTY() int DestructCount = 0;
    UPROPERTY() int TickCount = 0;
    UPROPERTY() float DeltaTotal = 0.0f;
    UFUNCTION(BlueprintOverride) void OnInitialized()
    {
        InitializedCount++;
        if (ScoreText != nullptr) InitializedBindingMask += 1;
        if (HealthBar != nullptr) InitializedBindingMask += 2;
        if (RestartButton != nullptr) InitializedBindingMask += 4;
    }
    UFUNCTION(BlueprintOverride) void Construct() { ConstructCount++; }
    UFUNCTION(BlueprintOverride) void Destruct() { DestructCount++; }
    UFUNCTION(BlueprintOverride) void Tick(FGeometry Geometry, float DeltaTime)
    { TickCount++; DeltaTotal += DeltaTime; }
}
UCLASS()
class UPlainWidgetControl : UUserWidget
{
}
)AS"), TEXT("UBoundWidgetControl"));
        if (!Class) return;
        FModuleManager::LoadModuleChecked<IModuleInterface>(TEXT("UMGEditor"));
        UPackage* Package = CreatePackage(*(TEXT("/Game/AngelscriptRuntimeTests/WidgetControl_") + Fixture.Id));
        // Populate a normal Widget Blueprint before reparenting to required bindings.
        TStrongObjectPtr<UWidgetBlueprint> Blueprint(Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(
            UUserWidget::StaticClass(), Package, FName(TEXT("WBP_Control")), BPTYPE_Normal,
            UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass())));
        ASSERT_THAT(IsNotNull(Blueprint.Get()));
        ASSERT_THAT(IsNotNull(Blueprint->WidgetTree.Get()));
        FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
        ASSERT_THAT(IsTrue(Blueprint->Status == BS_UpToDate));
        TestRunner->TestFalse(TEXT("Native-only Widget Blueprint keeps Tick gate disabled"),
            Blueprint->GeneratedClass->GetDefaultObject<UUserWidget>()->bHasScriptImplementedTick);
        UVerticalBox* Root = Blueprint->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Root"));
        Blueprint->WidgetTree->RootWidget = Root;
        Root->AddChild(Blueprint->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ScoreText")));
        Root->AddChild(Blueprint->WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("HealthBar")));
        Root->AddChild(Blueprint->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("RestartButton")));
        Blueprint->ParentClass = Class;
        Blueprint->bIsNewlyCreated = false;
        FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
        ASSERT_THAT(IsTrue(Blueprint->Status == BS_UpToDate));
        UWidgetBlueprintGeneratedClass* Generated = Cast<UWidgetBlueprintGeneratedClass>(Blueprint->GeneratedClass);
        ASSERT_THAT(IsNotNull(Generated));
        TestRunner->TestTrue(TEXT("Compiled Widget Blueprint inherits exact script class"), Generated->GetSuperClass() == Class);
        TestRunner->TestTrue(TEXT("Compiled Widget Blueprint retains inherited AS Tick gate"),
            Generated->GetDefaultObject<UUserWidget>()->bHasScriptImplementedTick);
        FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
        ASSERT_THAT(IsTrue(Blueprint->Status == BS_UpToDate));
        Generated = Cast<UWidgetBlueprintGeneratedClass>(Blueprint->GeneratedClass);
        ASSERT_THAT(IsNotNull(Generated));
        TestRunner->TestTrue(TEXT("Recompilation retains inherited AS Tick gate"),
            Generated->GetDefaultObject<UUserWidget>()->bHasScriptImplementedTick);
        UClass* PlainClass = Fixture.Runtime.FindScriptClass(TEXT("UPlainWidgetControl"));
        ASSERT_THAT(IsNotNull(PlainClass));
        TStrongObjectPtr<UWidgetBlueprint> PlainBlueprint(Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(
            PlainClass, Package, FName(TEXT("WBP_NoTick")), BPTYPE_Normal,
            UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass())));
        ASSERT_THAT(IsNotNull(PlainBlueprint.Get()));
        FKismetEditorUtilities::CompileBlueprint(PlainBlueprint.Get());
        ASSERT_THAT(IsTrue(PlainBlueprint->Status == BS_UpToDate));
        TestRunner->TestFalse(TEXT("AS parent without Tick keeps native gate disabled"),
            PlainBlueprint->GeneratedClass->GetDefaultObject<UUserWidget>()->bHasScriptImplementedTick);
        TStrongObjectPtr<UWidgetBlueprint> Grandchild(Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(
            Generated, Package, FName(TEXT("WBP_Grandchild")), BPTYPE_Normal,
            UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass())));
        ASSERT_THAT(IsNotNull(Grandchild.Get()));
        ASSERT_THAT(IsTrue(Grandchild->Status == BS_UpToDate));
        TestRunner->TestTrue(TEXT("Blueprint grandchild retains inherited AS Tick gate"),
            Grandchild->GeneratedClass->GetDefaultObject<UUserWidget>()->bHasScriptImplementedTick);
        TestRunner->TestTrue(TEXT("Inherited property retains AS owner"), FindFProperty<FObjectProperty>(Generated, TEXT("ScoreText"))->GetOwnerClass() == Class);
        APlayerController* FirstController = Fixture.AddPlayer(*TestRunner, 0);
        APlayerController* SecondController = Fixture.AddPlayer(*TestRunner, 1);
        ASSERT_THAT(IsNotNull(FirstController));
        ASSERT_THAT(IsNotNull(SecondController));
        TStrongObjectPtr<UUserWidget> First(CreateWidget<UUserWidget>(FirstController, Generated));
        TStrongObjectPtr<UUserWidget> Second(CreateWidget<UUserWidget>(SecondController, Grandchild->GeneratedClass.Get()));
        ASSERT_THAT(IsNotNull(First.Get()));
        ASSERT_THAT(IsNotNull(Second.Get()));
        for (UUserWidget* Widget : {First.Get(), Second.Get()})
        {
            TestRunner->TestEqual(TEXT("Blueprint native initialization dispatched once"), Int(Widget, TEXT("InitializedCount")), 1);
            TestRunner->TestEqual(TEXT("All three controls bound before script initialized"), Int(Widget, TEXT("InitializedBindingMask")), 7);
            for (const TCHAR* Name : {TEXT("ScoreText"), TEXT("HealthBar"), TEXT("RestartButton")})
            {
                UObject* Bound = ObjectValue(Widget, Name);
                TestRunner->TestNotNull(TEXT("Bound native widget"), Bound);
                TestRunner->TestTrue(TEXT("Property points to exact instance widget"), Bound == Widget->GetWidgetFromName(Name));
                TestRunner->TestTrue(TEXT("Bound controls are duplicated per instance"), Bound != ObjectValue(Widget == First.Get() ? Second.Get() : First.Get(), Name));
                TestRunner->TestTrue(TEXT("Bound control belongs to the instance tree"), Bound && Bound->GetOuter() == Widget->WidgetTree);
            }
        }
        TWeakObjectPtr<UObject> FirstText = ObjectValue(First.Get(), TEXT("ScoreText"));
        CollectGarbage(RF_NoFlags);
        TestRunner->TestTrue(TEXT("Native widget tree and UPROPERTY retain bound control through GC"), FirstText.IsValid());
        TestRunner->TestTrue(TEXT("GC retains exact bound identity"), FirstText.Get() == ObjectValue(First.Get(), TEXT("ScoreText")));
        TSharedRef<SWidget> Slate = First->TakeWidget();
        TestRunner->TestEqual(TEXT("Native Slate wrapper"), Slate->GetType(), FName(TEXT("SObjectWidget")));
        if (Slate->GetType() != FName(TEXT("SObjectWidget"))) return;
        TSharedRef<SObjectWidget> Wrapper = StaticCastSharedRef<SObjectWidget>(Slate);
        TestRunner->TestEqual(TEXT("TakeWidget invokes inherited AS Construct"), Int(First.Get(), TEXT("ConstructCount")), 1);
        const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(80.0f, 40.0f), FSlateLayoutTransform());
        Wrapper->Tick(Geometry, 1.0, 0.125f);
        TestRunner->TestEqual(TEXT("Native Slate tick reaches inherited AS Tick"), Int(First.Get(), TEXT("TickCount")), 1);
        TestRunner->TestEqual(TEXT("Delta preserved through Blueprint parent"), Number(First.Get(), TEXT("DeltaTotal")), 0.125);
        TestRunner->TestEqual(TEXT("Second widget does not receive first widget Tick"), Int(Second.Get(), TEXT("TickCount")), 0);
        TSharedRef<SWidget> SecondSlate = Second->TakeWidget();
        TestRunner->TestEqual(TEXT("Grandchild native Slate wrapper"), SecondSlate->GetType(), FName(TEXT("SObjectWidget")));
        if (SecondSlate->GetType() != FName(TEXT("SObjectWidget"))) return;
        TSharedRef<SObjectWidget> SecondWrapper = StaticCastSharedRef<SObjectWidget>(SecondSlate);
        SecondWrapper->Tick(Geometry, 2.0, 0.25f);
        TestRunner->TestEqual(TEXT("Grandchild native Tick reaches AS ancestor"), Int(Second.Get(), TEXT("TickCount")), 1);
        TestRunner->TestEqual(TEXT("Grandchild preserves its delta"), Number(Second.Get(), TEXT("DeltaTotal")), 0.25);
        TestRunner->TestEqual(TEXT("Grandchild Tick leaves first widget unchanged"), Int(First.Get(), TEXT("TickCount")), 1);
        SecondWrapper->ResetWidget();
        TestRunner->TestEqual(TEXT("Grandchild release dispatches AS Destruct"), Int(Second.Get(), TEXT("DestructCount")), 1);
        Wrapper->ResetWidget();
        TestRunner->TestEqual(TEXT("Native release reaches inherited AS Destruct"), Int(First.Get(), TEXT("DestructCount")), 1);
        TestRunner->TestEqual(TEXT("Initialization remains once after Slate lifecycle"), Int(First.Get(), TEXT("InitializedCount")), 1);
        TestRunner->AddInfo(TEXT("Widget Blueprint binding: instances=2 boundBeforeInitialized=7,7 exactTreeIdentity=1 GC=1 construct=1 tick=1 destruct=1"));
    }
};
}
#endif
