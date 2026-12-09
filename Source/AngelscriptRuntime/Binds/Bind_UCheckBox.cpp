#include "AngelscriptBinds.h"
#include "Components/CheckBox.h"

#include "Binds/Bind_NativeMulticastDelegate.h"

using FOnCheckBoxComponentStateChangedHost = AngelscriptNativeMulticastDelegateBinds::TEvent<FOnCheckBoxComponentStateChanged,UCheckBox>;

AS_FORCE_LINK const FAngelscriptBind Bind_UCheckBox_DynamicEventTypes(
    TEXT("UCheckBox.DynamicEventTypes"),EAngelscriptBindPhase::TypeDeclarations,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        FOnCheckBoxComponentStateChangedHost::Declare(Binds,TEXT("FOnCheckBoxComponentStateChanged"),TEXT("OnCheckStateChanged"),TEXT("Components/CheckBox.h"));
    });

AS_FORCE_LINK const FAngelscriptBind Bind_UCheckBox_CommonControls(
    TEXT("UCheckBox.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UCheckBox");
#if !WITH_UHT_ENGINE_BINDING
        Control.Method("void SetIsChecked(bool InIsChecked)", METHOD_TRIVIAL(UCheckBox, SetIsChecked));
#endif
        Control.Method("void SetCheckedState(ECheckBoxState InCheckedState)", METHOD_TRIVIAL(UCheckBox, SetCheckedState));
#if !WITH_UHT_ENGINE_BINDING
        Control.Method("bool IsChecked() const", METHOD_TRIVIAL(UCheckBox, IsChecked));
#endif
        FOnCheckBoxComponentStateChangedHost::Bind(Binds,TEXT("FOnCheckBoxComponentStateChanged"));
        Binds.ExistingClassForTarget("UCheckBox").Property("FOnCheckBoxComponentStateChanged OnCheckStateChanged",&UCheckBox::OnCheckStateChanged);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UCheckBox() { return 1; } }
