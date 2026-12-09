#include "AngelscriptBinds.h"
#include "Components/OverlaySlot.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UOverlaySlot_Layout(
    TEXT("UOverlaySlot.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UOverlaySlot");
#if !WITH_UHT_ENGINE_BINDING
        Control.Method("void SetPadding(FMargin InPadding)", METHOD_TRIVIAL(UOverlaySlot, SetPadding));
#endif
        Control.Method("void SetHorizontalAlignment(EHorizontalAlignment InHorizontalAlignment)", METHOD_TRIVIAL(UOverlaySlot, SetHorizontalAlignment));
        Control.Method("void SetVerticalAlignment(EVerticalAlignment InVerticalAlignment)", METHOD_TRIVIAL(UOverlaySlot, SetVerticalAlignment));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UOverlaySlot() { return 1; } }
