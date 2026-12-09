#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UHorizontalBox_Layout(
    TEXT("UHorizontalBox.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UHorizontalBox");
        Control.Method("UHorizontalBoxSlot AddChildToHorizontalBox(UWidget Content)", METHOD_TRIVIAL(UHorizontalBox, AddChildToHorizontalBox));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UHorizontalBox() { return 1; } }
#endif
