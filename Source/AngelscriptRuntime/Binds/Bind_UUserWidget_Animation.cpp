#include "AngelscriptBinds.h"
#include "Animation/WidgetAnimation.h"
#include "Animation/WidgetAnimationEvents.h"
#include "Animation/WidgetAnimationHandle.h"
#include "Blueprint/UserWidget.h"
#include "Binds/Bind_NativeSingleCastDelegate.h"
#include "UObject/UnrealType.h"

using FWidgetAnimationEventHost=AngelscriptNativeSingleCastDelegateBinds::TEvent<FWidgetAnimationDynamicEvent>;

AS_FORCE_LINK const FAngelscriptBind Bind_UUserWidget_AnimationEventType(
    TEXT("UUserWidget.AnimationEventType"),EAngelscriptBindPhase::TypeDeclarations,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        UFunction* Function=UUserWidget::StaticClass()->FindFunctionByName(TEXT("BindToAnimationStarted"));
        const auto* Delegate=FindFProperty<FDelegateProperty>(Function,TEXT("Delegate"));
        check(Delegate&&Delegate->SignatureFunction);
        FWidgetAnimationEventHost::Declare(Binds,TEXT("FWidgetAnimationDynamicEvent"),
            CastChecked<UDelegateFunction>(Delegate->SignatureFunction),TEXT("Animation/WidgetAnimationEvents.h"));
    });

AS_FORCE_LINK const FAngelscriptBind Bind_UUserWidget_Animation(
    TEXT("UUserWidget.Animation"),EAngelscriptBindPhase::ExplicitBindings,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        FWidgetAnimationEventHost::Bind(Binds,TEXT("FWidgetAnimationDynamicEvent"));
#if !WITH_UHT_ENGINE_BINDING
        auto Handle=Binds.ExistingClassForTarget("FWidgetAnimationHandle");
        Handle.Method("bool IsValid() const",METHOD_TRIVIAL(FWidgetAnimationHandle,IsValid));
        Handle.Method("FName GetUserTag() const",METHOD_TRIVIAL(FWidgetAnimationHandle,GetUserTag));
        Handle.Method("void SetUserTag(FName InUserTag)",METHOD_TRIVIAL(FWidgetAnimationHandle,SetUserTag));
#endif
        auto Widget=Binds.ExistingClassForTarget("UUserWidget");
        Widget.Method("FWidgetAnimationHandle PlayAnimation(UWidgetAnimation InAnimation,float32 StartAtTime=0.0f,int NumLoopsToPlay=1,EUMGSequencePlayMode PlayMode=EUMGSequencePlayMode::Forward,float32 PlaybackSpeed=1.0f,bool bRestoreState=false)",
            METHOD_TRIVIAL(UUserWidget,PlayAnimation));
#if !WITH_UHT_ENGINE_BINDING
        Widget.Method("void StopAnimation(const UWidgetAnimation InAnimation)",METHOD_TRIVIAL(UUserWidget,StopAnimation));
        Widget.Method("float32 PauseAnimation(const UWidgetAnimation InAnimation)",METHOD_TRIVIAL(UUserWidget,PauseAnimation));
        Widget.Method("void ReverseAnimation(const UWidgetAnimation InAnimation)",METHOD_TRIVIAL(UUserWidget,ReverseAnimation));
        Widget.Method("bool IsAnimationPlaying(const UWidgetAnimation InAnimation) const",METHOD_TRIVIAL(UUserWidget,IsAnimationPlaying));
        Widget.Method("float32 GetAnimationCurrentTime(const UWidgetAnimation InAnimation) const",METHOD_TRIVIAL(UUserWidget,GetAnimationCurrentTime));
        Widget.Method("void SetAnimationCurrentTime(const UWidgetAnimation InAnimation,float32 InTime)",METHOD_TRIVIAL(UUserWidget,SetAnimationCurrentTime));
#endif
        Widget.Method("void SetNumLoopsToPlay(const UWidgetAnimation InAnimation,int NumLoopsToPlay)",METHOD_TRIVIAL(UUserWidget,SetNumLoopsToPlay));
        Widget.Method("void SetPlaybackSpeed(const UWidgetAnimation InAnimation,float32 PlaybackSpeed=1.0f)",METHOD_TRIVIAL(UUserWidget,SetPlaybackSpeed));
#if !WITH_UHT_ENGINE_BINDING
        Widget.Method("bool IsAnimationPlayingForward(const UWidgetAnimation InAnimation)",METHOD_TRIVIAL(UUserWidget,IsAnimationPlayingForward));
#endif
        Widget.Method("void BindToAnimationStarted(UWidgetAnimation Animation,FWidgetAnimationDynamicEvent Delegate)",METHOD_TRIVIAL(UUserWidget,BindToAnimationStarted));
        Widget.Method("void BindToAnimationFinished(UWidgetAnimation Animation,FWidgetAnimationDynamicEvent Delegate)",METHOD_TRIVIAL(UUserWidget,BindToAnimationFinished));
        Widget.Method("void UnbindFromAnimationStarted(UWidgetAnimation Animation,FWidgetAnimationDynamicEvent Delegate)",METHOD_TRIVIAL(UUserWidget,UnbindFromAnimationStarted));
        Widget.Method("void UnbindFromAnimationFinished(UWidgetAnimation Animation,FWidgetAnimationDynamicEvent Delegate)",METHOD_TRIVIAL(UUserWidget,UnbindFromAnimationFinished));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UUserWidget_Animation() { return 1; } }
