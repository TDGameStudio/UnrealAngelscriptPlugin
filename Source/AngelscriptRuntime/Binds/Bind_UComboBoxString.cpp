#include "AngelscriptBinds.h"
#include "Components/ComboBoxString.h"

#include "Binds/Bind_NativeMulticastDelegate.h"

using FOnSelectionChangedEvent__ComboBoxStringHost = AngelscriptNativeMulticastDelegateBinds::TEvent<UComboBoxString::FOnSelectionChangedEvent,UComboBoxString>;

AS_FORCE_LINK const FAngelscriptBind Bind_UComboBoxString_DynamicEventTypes(
    TEXT("UComboBoxString.DynamicEventTypes"),EAngelscriptBindPhase::TypeDeclarations,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        FOnSelectionChangedEvent__ComboBoxStringHost::Declare(Binds,TEXT("FOnSelectionChangedEvent__ComboBoxString"),TEXT("OnSelectionChanged"),TEXT("Components/ComboBoxString.h"));
    });

AS_FORCE_LINK const FAngelscriptBind Bind_UComboBoxString_Options(
    TEXT("UComboBoxString.Options"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
#if !WITH_UHT_ENGINE_BINDING
        auto Combo = Binds.ExistingClassForTarget("UComboBoxString");
        Combo.Method("void AddOption(const FString& Option)", METHOD_TRIVIAL(UComboBoxString, AddOption));
        Combo.Method("bool RemoveOption(const FString& Option)", METHOD_TRIVIAL(UComboBoxString, RemoveOption));
        Combo.Method("int32 FindOptionIndex(const FString& Option) const", METHOD_TRIVIAL(UComboBoxString, FindOptionIndex));
        Combo.Method("void SetSelectedOption(FString Option)", METHOD_TRIVIAL(UComboBoxString, SetSelectedOption));
        Combo.Method("FString GetSelectedOption() const", METHOD_TRIVIAL(UComboBoxString, GetSelectedOption));
        Combo.Method("int32 GetOptionCount() const", METHOD_TRIVIAL(UComboBoxString, GetOptionCount));
#endif
        FOnSelectionChangedEvent__ComboBoxStringHost::Bind(Binds,TEXT("FOnSelectionChangedEvent__ComboBoxString"));
        Binds.ExistingClassForTarget("UComboBoxString").Property("FOnSelectionChangedEvent__ComboBoxString OnSelectionChanged",&UComboBoxString::OnSelectionChanged);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UComboBoxString() { return 1; } }
