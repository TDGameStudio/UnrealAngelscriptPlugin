#include "AngelscriptBinds.h"
#include "Bind_UUserWidget.h"

AS_FORCE_LINK const FAngelscriptBind Bind_FSlateColor_HostStyle(
    TEXT("FSlateColor.HostStyle"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        Binds.ExistingClassForTarget("FSlateColor").ImplicitConstructor(
            "void f(EStyleColor InColorTableId)",
            &FAngelscriptUUserWidgetBinds::ConstructSlateColorStyle).NoDiscard();
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FSlateColor() { return 1; } }
