#include "AngelscriptBinds.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UVerticalBox_Layout(
    TEXT("UVerticalBox.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsHostTarget()) return;
        auto Control = Binds.ExistingClassForTarget("UVerticalBox");
        Control.Method("UVerticalBoxSlot AddChildToVerticalBox(UWidget Content)", METHOD_TRIVIAL(UVerticalBox, AddChildToVerticalBox));
    });
