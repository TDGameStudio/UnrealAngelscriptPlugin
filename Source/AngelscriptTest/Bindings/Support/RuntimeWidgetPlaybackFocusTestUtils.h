#pragma once
#include "RuntimeWidgetEventTestUtils.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Animation/WidgetAnimation.h"
#include "Animation/WidgetAnimationHandle.h"
#include "Animation/WidgetAnimationState.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
#include "InputCoreTypes.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "Slate/SceneViewport.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SViewport.h"
#include "Widgets/SVirtualWindow.h"
#include "MovieScene.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Tracks/MovieSceneFloatTrack.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
namespace AngelscriptWidgetPlaybackFocusTests
{
    using AngelscriptWidgetEventTests::FFunctionInvoker;
    extern const TCHAR* PlaybackSource;
    extern const TCHAR* FocusSource;
    extern const TCHAR* HostSource;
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
                FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/widget-playback-focus") / Id);
            if (!Test.TestTrue(TEXT("Write widget control source"),
                IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / TEXT("WidgetControl.as"))))) return nullptr;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASWidgetPlaybackFocus_") + Id;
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
            Instance->InitializeStandalone(FName(*(TEXT("ASWidgetPlaybackFocus_") + Id)), GetTransientPackage());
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

    template<typename P,typename V> V Value(UObject* Object,const TCHAR* Name)
    {
        const auto* Property=Object?FindFProperty<P>(Object->GetClass(),Name):nullptr;
        return Property?V(Property->GetPropertyValue_InContainer(Object)):V();
    }
    inline int32 Int(UObject* Object,const TCHAR* Name){return Value<FIntProperty,int32>(Object,Name);}
    inline bool Bool(UObject* Object,const TCHAR* Name){return Value<FBoolProperty,bool>(Object,Name);}
    inline float Number(UObject* Object,const TCHAR* Name){return Value<FFloatProperty,float>(Object,Name);}
    inline bool Call(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,const TArray<UObject*>& Arguments={})
    {
        FFunctionInvoker Function(Test,Object,Name);for(UObject* Argument:Arguments)Function.AddParam(Argument);
        return Function.IsValid()&&Function.Call();
    }
    inline FWidgetAnimationHandle* Handle(FAutomationTestBase& Test,UObject* Widget,const TCHAR* Name)
    {
        auto* Property=Widget?FindFProperty<FStructProperty>(Widget->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(TEXT("Published animation handle property"),Property))return nullptr;
        if(!Test.TestTrue(TEXT("Exact UE5.8 animation handle storage"),Property->Struct==FWidgetAnimationHandle::StaticStruct()
            &&Property->GetSize()==sizeof(FWidgetAnimationHandle)
            &&Property->GetOffset_ForInternal()%alignof(FWidgetAnimationHandle)==0))return nullptr;
        return Property->ContainerPtrToValuePtr<FWidgetAnimationHandle>(Widget);
    }
    struct FVirtualFocus
    {
        FWidgetFixture& Fixture;
        TSharedPtr<SVirtualWindow> Window;
        TSharedPtr<SViewport> SlateViewport;
        TSharedPtr<FSceneViewport> Scene;
        TWeakPtr<SWidget> PreviousKeyboard;
        explicit FVirtualFocus(FWidgetFixture& InFixture):Fixture(InFixture){}
        bool Install(FAutomationTestBase& Test,UUserWidget* Widget)
        {
            if(!Test.TestTrue(TEXT("Slate initialized for real virtual-window focus"),FSlateApplication::IsInitialized()))return false;
            auto& App=FSlateApplication::Get();PreviousKeyboard=App.GetKeyboardFocusedWidget();
            SlateViewport=SNew(SViewport);Scene=Fixture.Viewport->CreateViewport(SlateViewport);
            if(!Test.TestTrue(TEXT("Native scene viewport associated with actual client"),Fixture.Viewport->GetGameViewport()==Scene.Get()
                &&Fixture.Viewport->GetGameViewportWidget()==SlateViewport))return false;
            Window=SNew(SVirtualWindow).Size(FVector2D(640,480));Window->SetIsFocusable(true);
            Window->SetContent(SNew(SOverlay)+SOverlay::Slot()[SlateViewport.ToSharedRef()]+SOverlay::Slot()[Widget->TakeWidget()]);
            App.RegisterVirtualWindow(Window.ToSharedRef());Window->SlatePrepass();
            return true;
        }
        ~FVirtualFocus()
        {
            if(Window&&FSlateApplication::IsInitialized())
            {
                auto& App=FSlateApplication::Get();auto Focus=App.GetKeyboardFocusedWidget();
                if(Focus&&App.FindWidgetWindow(Focus.ToSharedRef())==Window)
                {
                    if(auto Previous=PreviousKeyboard.Pin())App.SetKeyboardFocus(Previous);else App.ClearKeyboardFocus();
                }
                App.UnregisterVirtualWindow(Window.ToSharedRef());Window.Reset();
            }
            Scene.Reset();SlateViewport.Reset();
        }
    };
    inline UButton* AddFocusButtons(FAutomationTestBase& Test,UUserWidget* Widget,UButton*& Second)
    {
        auto* Root=Widget->WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("FocusRoot"));
        auto* First=Widget->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("FirstFocus"));
        Second=Widget->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("SecondFocus"));
        if(!Test.TestNotNull(TEXT("Native first focus button"),First)||!Test.TestNotNull(TEXT("Native second focus button"),Second)
            ||!Test.TestNotNull(TEXT("Native focus root"),Root))return nullptr;
        Root->AddChildToHorizontalBox(First);Root->AddChildToHorizontalBox(Second);Widget->WidgetTree->RootWidget=Root;return First;
    }
    inline bool Press(FAutomationTestBase& Test,APlayerController* Player,FSceneViewport* Scene)
    {
        // FlushPressedKeys queues IE_Released; consume that input frame before a new press.
        // Otherwise native ProcessNonAxesKeys sees one press and one release and stays up.
        Player->PlayerInput->ProcessInputStack(TArray<UInputComponent*>(),0.016f,false);
        Player->PlayerInput->InputKey(FInputKeyEventArgs(Scene,FInputDeviceId::CreateFromInternalId(0),EKeys::A,IE_Pressed,FPlatformTime::Cycles64()));
        Player->PlayerInput->ProcessInputStack(TArray<UInputComponent*>(),0.016f,false);
        return Test.TestTrue(TEXT("Native injected key is pressed before mode change"),Player->PlayerInput->IsPressed(EKeys::A));
    }
}
#endif
