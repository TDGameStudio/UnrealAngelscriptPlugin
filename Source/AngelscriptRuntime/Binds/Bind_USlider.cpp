#include "AngelscriptBinds.h"
#include "Components/Slider.h"

#include "Binds/Bind_NativeMulticastDelegate.h"

using FOnFloatValueChangedEventHost = AngelscriptNativeMulticastDelegateBinds::TEvent<FOnFloatValueChangedEvent,USlider>;

AS_FORCE_LINK const FAngelscriptBind Bind_USlider_DynamicEventTypes(
    TEXT("USlider.DynamicEventTypes"),EAngelscriptBindPhase::TypeDeclarations,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        FOnFloatValueChangedEventHost::Declare(Binds,TEXT("FOnFloatValueChangedEvent"),TEXT("OnValueChanged"),TEXT("Components/Slider.h"));
    });

AS_FORCE_LINK const FAngelscriptBind Bind_USlider_CommonControls(
    TEXT("USlider.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
#if !WITH_UHT_ENGINE_BINDING
        auto Control = Binds.ExistingClassForTarget("USlider");
        Control.Method("void SetMinValue(float32 InValue)", METHOD_TRIVIAL(USlider, SetMinValue));
        Control.Method("void SetMaxValue(float32 InValue)", METHOD_TRIVIAL(USlider, SetMaxValue));
        Control.Method("void SetStepSize(float32 InValue)", METHOD_TRIVIAL(USlider, SetStepSize));
        Control.Method("void SetValue(float32 InValue)", METHOD_TRIVIAL(USlider, SetValue));
        Control.Method("float32 GetValue() const", METHOD_TRIVIAL(USlider, GetValue));
#endif
        FOnFloatValueChangedEventHost::Bind(Binds,TEXT("FOnFloatValueChangedEvent"));
        Binds.ExistingClassForTarget("USlider").Property("FOnFloatValueChangedEvent OnValueChanged",&USlider::OnValueChanged);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_USlider() { return 1; } }
