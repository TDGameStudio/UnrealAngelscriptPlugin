#include "AngelscriptBinds.h"
#include "Components/Button.h"

#include "Binds/Bind_NativeMulticastDelegate.h"

using FOnButtonClickedEventHost = AngelscriptNativeMulticastDelegateBinds::TEvent<FOnButtonClickedEvent,UButton>;
using FOnButtonPressedEventHost = AngelscriptNativeMulticastDelegateBinds::TEvent<FOnButtonPressedEvent,UButton>;
using FOnButtonReleasedEventHost = AngelscriptNativeMulticastDelegateBinds::TEvent<FOnButtonReleasedEvent,UButton>;
using FOnButtonHoverEventHost = AngelscriptNativeMulticastDelegateBinds::TEvent<FOnButtonHoverEvent,UButton>;

AS_FORCE_LINK const FAngelscriptBind Bind_UButton_DynamicEventTypes(
    TEXT("UButton.DynamicEventTypes"),EAngelscriptBindPhase::TypeDeclarations,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        FOnButtonClickedEventHost::Declare(Binds,TEXT("FOnButtonClickedEvent"),TEXT("OnClicked"),TEXT("Components/Button.h"));
        FOnButtonPressedEventHost::Declare(Binds,TEXT("FOnButtonPressedEvent"),TEXT("OnPressed"),TEXT("Components/Button.h"));
        FOnButtonReleasedEventHost::Declare(Binds,TEXT("FOnButtonReleasedEvent"),TEXT("OnReleased"),TEXT("Components/Button.h"));
        FOnButtonHoverEventHost::Declare(Binds,TEXT("FOnButtonHoverEvent"),TEXT("OnUnhovered"),TEXT("Components/Button.h"));
    });

AS_FORCE_LINK const FAngelscriptBind Bind_UButton_CommonControls(
    TEXT("UButton.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UButton");
#if !WITH_UHT_ENGINE_BINDING
        Control.Method("void SetColorAndOpacity(FLinearColor InColorAndOpacity)", METHOD_TRIVIAL(UButton, SetColorAndOpacity));
        Control.Method("void SetBackgroundColor(FLinearColor InBackgroundColor)", METHOD_TRIVIAL(UButton, SetBackgroundColor));
        Control.Method("void SetStyle(const FButtonStyle& InStyle)", METHOD_TRIVIAL(UButton, SetStyle));
#endif
        PRAGMA_DISABLE_DEPRECATION_WARNINGS
        Control.Property("FButtonStyle WidgetStyle", &UButton::WidgetStyle);
        PRAGMA_ENABLE_DEPRECATION_WARNINGS
        FOnButtonClickedEventHost::Bind(Binds,TEXT("FOnButtonClickedEvent"));
        FOnButtonPressedEventHost::Bind(Binds,TEXT("FOnButtonPressedEvent"));
        FOnButtonReleasedEventHost::Bind(Binds,TEXT("FOnButtonReleasedEvent"));
        FOnButtonHoverEventHost::Bind(Binds,TEXT("FOnButtonHoverEvent"));
        Binds.ExistingClassForTarget("UButton").Property("FOnButtonClickedEvent OnClicked",&UButton::OnClicked);
        Binds.ExistingClassForTarget("UButton").Property("FOnButtonPressedEvent OnPressed",&UButton::OnPressed);
        Binds.ExistingClassForTarget("UButton").Property("FOnButtonReleasedEvent OnReleased",&UButton::OnReleased);
        Binds.ExistingClassForTarget("UButton").Property("FOnButtonHoverEvent OnHovered",&UButton::OnHovered);
        Binds.ExistingClassForTarget("UButton").Property("FOnButtonHoverEvent OnUnhovered",&UButton::OnUnhovered);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UButton() { return 1; } }
