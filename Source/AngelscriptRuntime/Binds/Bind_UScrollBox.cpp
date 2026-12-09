#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/ScrollBox.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UScrollBox_Layout(
    TEXT("UScrollBox.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UScrollBox");
        Control.Method("void SetScrollOffset(float32 NewScrollOffset)", METHOD_TRIVIAL(UScrollBox, SetScrollOffset));
        Control.Method("void ScrollToStart()", METHOD_TRIVIAL(UScrollBox, ScrollToStart));
        Control.Method("void ScrollToEnd()", METHOD_TRIVIAL(UScrollBox, ScrollToEnd));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UScrollBox() { return 1; } }
#endif
