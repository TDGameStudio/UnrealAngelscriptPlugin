#include "AngelscriptBinds.h"
#include "Components/CheckBox.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UCheckBox_CommonControls(
    TEXT("UCheckBox.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsHostTarget()) return;
        auto Control = Binds.ExistingClassForTarget("UCheckBox");
        Control.Method("void SetIsChecked(bool InIsChecked)", METHOD_TRIVIAL(UCheckBox, SetIsChecked));
        Control.Method("void SetCheckedState(ECheckBoxState InCheckedState)", METHOD_TRIVIAL(UCheckBox, SetCheckedState));
        Control.Method("bool IsChecked() const", METHOD_TRIVIAL(UCheckBox, IsChecked));
    });
