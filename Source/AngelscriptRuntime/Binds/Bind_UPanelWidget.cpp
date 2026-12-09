#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/PanelWidget.h"
#include "Components/PanelSlot.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UPanelWidget_Layout(
    TEXT("UPanelWidget.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UPanelWidget");
        Control.Method("int32 GetChildrenCount() const", METHOD_TRIVIAL(UPanelWidget, GetChildrenCount));
        Control.Method("UWidget GetChildAt(int32 Index) const", METHOD_TRIVIAL(UPanelWidget, GetChildAt));
        Control.Method("bool RemoveChildAt(int32 Index)", METHOD_TRIVIAL(UPanelWidget, RemoveChildAt));
        Control.Method("bool HasAnyChildren() const", METHOD_TRIVIAL(UPanelWidget, HasAnyChildren));
        Control.Method("void ClearChildren()", METHOD_TRIVIAL(UPanelWidget, ClearChildren));
        Control.Method("UPanelSlot AddChild(UWidget Content)", METHODPR_TRIVIAL(UPanelSlot*, UPanelWidget, AddChild, (UWidget*)));
        Control.Method("bool RemoveChild(UWidget Content)", METHOD_TRIVIAL(UPanelWidget, RemoveChild));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UPanelWidget() { return 1; } }
#endif
