#include "AngelscriptBinds.h"
#include "Components/PanelWidget.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UPanelWidget_Layout(
    TEXT("UPanelWidget.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsHostTarget()) return;
        auto Control = Binds.ExistingClassForTarget("UPanelWidget");
        Control.Method("int32 GetChildrenCount() const", METHOD_TRIVIAL(UPanelWidget, GetChildrenCount));
        Control.Method("UWidget GetChildAt(int32 Index) const", METHOD_TRIVIAL(UPanelWidget, GetChildAt));
        Control.Method("bool RemoveChildAt(int32 Index)", METHOD_TRIVIAL(UPanelWidget, RemoveChildAt));
        Control.Method("bool HasAnyChildren() const", METHOD_TRIVIAL(UPanelWidget, HasAnyChildren));
        Control.Method("void ClearChildren()", METHOD_TRIVIAL(UPanelWidget, ClearChildren));
    });
