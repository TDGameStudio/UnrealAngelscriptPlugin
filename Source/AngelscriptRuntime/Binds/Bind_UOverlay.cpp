#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UOverlay_Layout(
    TEXT("UOverlay.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UOverlay");
        Control.Method("UOverlaySlot AddChildToOverlay(UWidget Content)", METHOD_TRIVIAL(UOverlay, AddChildToOverlay));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UOverlay() { return 1; } }
#endif
