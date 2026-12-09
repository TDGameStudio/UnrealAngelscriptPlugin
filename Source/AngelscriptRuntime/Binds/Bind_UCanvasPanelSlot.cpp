#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/CanvasPanelSlot.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UCanvasPanelSlot_Layout(
    TEXT("UCanvasPanelSlot.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UCanvasPanelSlot");
        Control.Method("void SetPosition(FVector2D InPosition)", METHOD_TRIVIAL(UCanvasPanelSlot, SetPosition));
        Control.Method("void SetSize(FVector2D InSize)", METHOD_TRIVIAL(UCanvasPanelSlot, SetSize));
        Control.Method("void SetAnchors(FAnchors InAnchors)", METHOD_TRIVIAL(UCanvasPanelSlot, SetAnchors));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UCanvasPanelSlot() { return 1; } }
#endif
