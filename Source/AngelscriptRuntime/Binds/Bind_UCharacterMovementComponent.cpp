#include "AngelscriptBinds.h"
#include "GameFramework/CharacterMovementComponent.h"

// Bind actual native float storage; script conversions use the declared float32 width.
AS_FORCE_LINK const FAngelscriptBind Bind_UCharacterMovementComponent_NativeProperties(
    TEXT("UCharacterMovementComponent.NativeProperties"), EAngelscriptBindPhase::PostReflectionBindings,
    [](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsHostTarget())return;
        auto Component=Binds.ReferenceClassForTarget("UCharacterMovementComponent",UCharacterMovementComponent::StaticClass());
        Component.Property("float32 MaxWalkSpeed",&UCharacterMovementComponent::MaxWalkSpeed);
        Component.Property("float32 JumpZVelocity",&UCharacterMovementComponent::JumpZVelocity);
        Component.Property("float32 GravityScale",&UCharacterMovementComponent::GravityScale);
    });
