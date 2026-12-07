#include "AngelscriptBinds.h"
#include "Styling/SlateTypes.h"

AS_FORCE_LINK const FAngelscriptBind Bind_FButtonStyle_HostResources(
    TEXT("FButtonStyle.HostResources"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Style = Binds.ExistingClassForTarget("FButtonStyle");
        Style.Property("FSlateBrush Normal", &FButtonStyle::Normal);
        Style.Property("FSlateBrush Hovered", &FButtonStyle::Hovered);
        Style.Property("FSlateBrush Pressed", &FButtonStyle::Pressed);
        Style.Property("FSlateBrush Disabled", &FButtonStyle::Disabled);
        Style.Property("FMargin NormalPadding", &FButtonStyle::NormalPadding);
        Style.Property("FMargin PressedPadding", &FButtonStyle::PressedPadding);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FButtonStyle() { return 1; } }
