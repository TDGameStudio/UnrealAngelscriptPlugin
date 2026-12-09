#include "AngelscriptBinds.h"
#include "Components/Widget.h"
#include "Components/PanelWidget.h"
#include "GameFramework/PlayerController.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UWidget_State(
    TEXT("UWidget.State"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Widget = Binds.ExistingClassForTarget("UWidget");
        Widget.Method("ESlateVisibility GetVisibility() const", METHOD_TRIVIAL(UWidget, GetVisibility));
        Widget.Method("void SetVisibility(ESlateVisibility InVisibility)", METHOD_TRIVIAL(UWidget, SetVisibility));
#if !WITH_UHT_ENGINE_BINDING
        Widget.Method("bool GetIsEnabled() const", METHOD_TRIVIAL(UWidget, GetIsEnabled));
        Widget.Method("void SetIsEnabled(bool bInIsEnabled)", METHOD_TRIVIAL(UWidget, SetIsEnabled));
        Widget.Method("void SetKeyboardFocus()", METHOD_TRIVIAL(UWidget, SetKeyboardFocus));
        Widget.Method("bool HasKeyboardFocus() const", METHOD_TRIVIAL(UWidget, HasKeyboardFocus));
        Widget.Method("void SetUserFocus(APlayerController PlayerController)", METHOD_TRIVIAL(UWidget, SetUserFocus));
        Widget.Method("UPanelWidget GetParent() const", METHOD_TRIVIAL(UWidget, GetParent));
#endif
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UWidget() { return 1; } }
