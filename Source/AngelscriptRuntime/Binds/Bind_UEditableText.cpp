#include "AngelscriptBinds.h"
#include "Components/EditableText.h"

#include "Binds/Bind_NativeMulticastDelegate.h"

using FOnEditableTextChangedEvent__EditableTextHost = AngelscriptNativeMulticastDelegateBinds::TEvent<UEditableText::FOnEditableTextChangedEvent,UEditableText>;
using FOnEditableTextCommittedEvent__EditableTextHost = AngelscriptNativeMulticastDelegateBinds::TEvent<UEditableText::FOnEditableTextCommittedEvent,UEditableText>;

AS_FORCE_LINK const FAngelscriptBind Bind_UEditableText_DynamicEventTypes(
    TEXT("UEditableText.DynamicEventTypes"),EAngelscriptBindPhase::TypeDeclarations,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        FOnEditableTextChangedEvent__EditableTextHost::Declare(Binds,TEXT("FOnEditableTextChangedEvent__EditableText"),TEXT("OnTextChanged"),TEXT("Components/EditableText.h"));
        FOnEditableTextCommittedEvent__EditableTextHost::Declare(Binds,TEXT("FOnEditableTextCommittedEvent__EditableText"),TEXT("OnTextCommitted"),TEXT("Components/EditableText.h"));
    });

AS_FORCE_LINK const FAngelscriptBind Bind_UEditableText_CommonControls(
    TEXT("UEditableText.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UEditableText");
#if !WITH_UHT_ENGINE_BINDING
        Control.Method("void SetText(FText InText)", METHOD_TRIVIAL(UEditableText, SetText));
        Control.Method("FText GetText() const", METHOD_TRIVIAL(UEditableText, GetText));
        Control.Method("void SetHintText(FText InHintText)", METHOD_TRIVIAL(UEditableText, SetHintText));
        Control.Method("void SetIsReadOnly(bool InbIsReadyOnly)", METHOD_TRIVIAL(UEditableText, SetIsReadOnly));
#endif
        Control.Method("void SetJustification(ETextJustify InJustification)", METHOD_TRIVIAL(UEditableText, SetJustification));
        FOnEditableTextChangedEvent__EditableTextHost::Bind(Binds,TEXT("FOnEditableTextChangedEvent__EditableText"));
        FOnEditableTextCommittedEvent__EditableTextHost::Bind(Binds,TEXT("FOnEditableTextCommittedEvent__EditableText"));
        Binds.ExistingClassForTarget("UEditableText").Property("FOnEditableTextChangedEvent__EditableText OnTextChanged",&UEditableText::OnTextChanged);
        Binds.ExistingClassForTarget("UEditableText").Property("FOnEditableTextCommittedEvent__EditableText OnTextCommitted",&UEditableText::OnTextCommitted);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UEditableText() { return 1; } }
