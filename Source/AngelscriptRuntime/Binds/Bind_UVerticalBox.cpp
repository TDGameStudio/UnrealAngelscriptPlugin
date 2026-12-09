#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UVerticalBox_Layout(
    TEXT("UVerticalBox.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UVerticalBox");
        Control.Method("UVerticalBoxSlot AddChildToVerticalBox(UWidget Content)", METHOD_TRIVIAL(UVerticalBox, AddChildToVerticalBox));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UVerticalBox() { return 1; } }
#endif
