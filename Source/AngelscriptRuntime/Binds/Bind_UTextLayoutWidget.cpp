#include "AngelscriptBinds.h"
#include "Components/TextWidgetTypes.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UTextLayoutWidget_CommonControls(
    TEXT("UTextLayoutWidget.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsHostTarget()) return;
        auto Control = Binds.ExistingClassForTarget("UTextLayoutWidget");
        Control.Method("void SetJustification(ETextJustify InJustification)", METHOD_TRIVIAL(UTextLayoutWidget, SetJustification));
    });
