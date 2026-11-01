#include "AngelscriptBinds.h"
#include "Components/EditableText.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UEditableText_CommonControls(
    TEXT("UEditableText.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsHostTarget()) return;
        auto Control = Binds.ExistingClassForTarget("UEditableText");
        Control.Method("void SetText(FText InText)", METHOD_TRIVIAL(UEditableText, SetText));
        Control.Method("FText GetText() const", METHOD_TRIVIAL(UEditableText, GetText));
        Control.Method("void SetHintText(FText InHintText)", METHOD_TRIVIAL(UEditableText, SetHintText));
        Control.Method("void SetIsReadOnly(bool InbIsReadyOnly)", METHOD_TRIVIAL(UEditableText, SetIsReadOnly));
        Control.Method("void SetJustification(ETextJustify InJustification)", METHOD_TRIVIAL(UEditableText, SetJustification));
    });
