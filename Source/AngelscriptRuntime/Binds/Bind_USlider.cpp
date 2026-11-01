#include "AngelscriptBinds.h"
#include "Components/Slider.h"

AS_FORCE_LINK const FAngelscriptBind Bind_USlider_CommonControls(
    TEXT("USlider.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsHostTarget()) return;
        auto Control = Binds.ExistingClassForTarget("USlider");
        Control.Method("void SetMinValue(float32 InValue)", METHOD_TRIVIAL(USlider, SetMinValue));
        Control.Method("void SetMaxValue(float32 InValue)", METHOD_TRIVIAL(USlider, SetMaxValue));
        Control.Method("void SetStepSize(float32 InValue)", METHOD_TRIVIAL(USlider, SetStepSize));
        Control.Method("void SetValue(float32 InValue)", METHOD_TRIVIAL(USlider, SetValue));
        Control.Method("float32 GetValue() const", METHOD_TRIVIAL(USlider, GetValue));
    });
