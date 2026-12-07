#include "AngelscriptBinds.h"
#include "GameFramework/SpringArmComponent.h"

// Bind actual native float storage; script conversions use the declared float32 width.
AS_FORCE_LINK const FAngelscriptBind Bind_USpringArmComponent_NativeProperties(
    TEXT("USpringArmComponent.NativeProperties"), EAngelscriptBindPhase::PostReflectionBindings,
    [](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        auto Component=Binds.ReferenceClassForTarget("USpringArmComponent",USpringArmComponent::StaticClass());
        Component.Property("float32 TargetArmLength",&USpringArmComponent::TargetArmLength);
        Component.Property("float32 CameraLagSpeed",&USpringArmComponent::CameraLagSpeed);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_USpringArmComponent() { return 1; } }
