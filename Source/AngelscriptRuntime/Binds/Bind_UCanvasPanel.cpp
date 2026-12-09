#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UCanvasPanel_Layout(
    TEXT("UCanvasPanel.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UCanvasPanel");
        Control.Method("UCanvasPanelSlot AddChildToCanvas(UWidget Content)", METHOD_TRIVIAL(UCanvasPanel, AddChildToCanvas));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UCanvasPanel() { return 1; } }
#endif
