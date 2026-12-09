#include "AngelscriptBinds.h"
#include "GameFramework/CharacterMovementComponent.h"

// Bind actual native float storage; script conversions use the declared float32 width.
AS_FORCE_LINK const FAngelscriptBind Bind_UCharacterMovementComponent_NativeProperties(
    TEXT("UCharacterMovementComponent.NativeProperties"), EAngelscriptBindPhase::PostReflectionBindings,
    [](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        auto Component=Binds.ReferenceClassForTarget("UCharacterMovementComponent",UCharacterMovementComponent::StaticClass());
        Component.Property("float32 MaxWalkSpeed",&UCharacterMovementComponent::MaxWalkSpeed);
        Component.Property("float32 JumpZVelocity",&UCharacterMovementComponent::JumpZVelocity);
        Component.Property("float32 GravityScale",&UCharacterMovementComponent::GravityScale);
        Component.Property("float32 MaxAcceleration",&UCharacterMovementComponent::MaxAcceleration);
        Component.Property("float32 BrakingDecelerationWalking",&UCharacterMovementComponent::BrakingDecelerationWalking);
        Component.Property("float32 GroundFriction",&UCharacterMovementComponent::GroundFriction);
        Component.Property("float32 AirControl",&UCharacterMovementComponent::AirControl);
        Component.Property("const EMovementMode MovementMode",&UCharacterMovementComponent::MovementMode);
        Component.Property("FVector Velocity",&UMovementComponent::Velocity);
        Component.Method("void SetMovementMode(EMovementMode NewMovementMode, uint8 NewCustomMode = 0)",METHOD(UCharacterMovementComponent,SetMovementMode));
#if !WITH_UHT_ENGINE_BINDING
        Component.Method("float32 GetMaxAcceleration() const",METHOD(UCharacterMovementComponent,GetMaxAcceleration));
        Component.Method("float32 GetMaxBrakingDeceleration() const",METHOD(UCharacterMovementComponent,GetMaxBrakingDeceleration));
        Component.Method("FVector GetCurrentAcceleration() const",METHOD(UCharacterMovementComponent,GetCurrentAcceleration));
        Component.Method("bool IsWalking() const",METHOD(UCharacterMovementComponent,IsWalking));
        Component.Method("bool IsFalling() const",METHOD(UCharacterMovementComponent,IsFalling));
        Component.Method("bool IsSwimming() const",METHOD(UCharacterMovementComponent,IsSwimming));
        Component.Method("bool IsFlying() const",METHOD(UCharacterMovementComponent,IsFlying));
#endif
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UCharacterMovementComponent() { return 1; } }
