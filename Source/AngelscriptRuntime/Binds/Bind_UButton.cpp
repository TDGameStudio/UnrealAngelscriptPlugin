#include "AngelscriptBinds.h"
#include "Components/Button.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UButton_CommonControls(
    TEXT("UButton.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsHostTarget()) return;
        auto Control = Binds.ExistingClassForTarget("UButton");
        Control.Method("void SetColorAndOpacity(FLinearColor InColorAndOpacity)", METHOD_TRIVIAL(UButton, SetColorAndOpacity));
        Control.Method("void SetBackgroundColor(FLinearColor InBackgroundColor)", METHOD_TRIVIAL(UButton, SetBackgroundColor));
        Control.Method("void SetStyle(const FButtonStyle& InStyle)", METHOD_TRIVIAL(UButton, SetStyle));
        PRAGMA_DISABLE_DEPRECATION_WARNINGS
        Control.Property("FButtonStyle WidgetStyle", &UButton::WidgetStyle);
        PRAGMA_ENABLE_DEPRECATION_WARNINGS
    });
