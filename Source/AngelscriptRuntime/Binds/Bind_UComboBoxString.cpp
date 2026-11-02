#include "AngelscriptBinds.h"
#include "Components/ComboBoxString.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UComboBoxString_Options(
    TEXT("UComboBoxString.Options"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsHostTarget()) return;
        auto Combo = Binds.ExistingClassForTarget("UComboBoxString");
        Combo.Method("void AddOption(const FString& Option)", METHOD_TRIVIAL(UComboBoxString, AddOption));
        Combo.Method("bool RemoveOption(const FString& Option)", METHOD_TRIVIAL(UComboBoxString, RemoveOption));
        Combo.Method("int32 FindOptionIndex(const FString& Option) const", METHOD_TRIVIAL(UComboBoxString, FindOptionIndex));
        Combo.Method("void SetSelectedOption(FString Option)", METHOD_TRIVIAL(UComboBoxString, SetSelectedOption));
        Combo.Method("FString GetSelectedOption() const", METHOD_TRIVIAL(UComboBoxString, GetSelectedOption));
        Combo.Method("int32 GetOptionCount() const", METHOD_TRIVIAL(UComboBoxString, GetOptionCount));
    });
