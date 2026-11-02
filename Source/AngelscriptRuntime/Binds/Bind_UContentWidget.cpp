#include "AngelscriptBinds.h"
#include "Components/ContentWidget.h"
#include "Components/PanelSlot.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UContentWidget_Content(
    TEXT("UContentWidget.Content"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsHostTarget()) return;
        auto Content = Binds.ExistingClassForTarget("UContentWidget");
        Content.Method("UPanelSlot SetContent(UWidget Content)", METHOD_TRIVIAL(UContentWidget, SetContent));
        Content.Method("UWidget GetContent() const", METHOD_TRIVIAL(UContentWidget, GetContent));
    });
