class UProjectileMovementComponent;
class USceneComponent;

struct FAngelscriptUProjectileMovementComponentBinds
{
	static const USceneComponent* GetHomingTargetComponent(const UProjectileMovementComponent* Component);
	static void SetHomingTargetComponent(UProjectileMovementComponent* Component, USceneComponent* HomingTargetComponent);
};

#include "AngelscriptBinds.h"

/**
 * UProjectileMovementComponent manual binding surface.
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                | Purpose / parameter notes                                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | const USceneComponent UProjectileMovementComponent.GetHomingTargetComponent() const;       | Returns the current homing target component while its weak reference remains valid.                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void UProjectileMovementComponent.SetHomingTargetComponent(                                | Sets the weak homing target component used when homing acceleration is enabled.                                      |
 * |     USceneComponent HomingTargetComponent);                                                | Registration is skipped only when UProjectileMovementComponent is unavailable.                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_UProjectileMovementComponent(
	TEXT("UProjectileMovementComponent"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		auto ProjectileMovement_ = Binds.ExistingClassForTarget("UProjectileMovementComponent");
		if (ProjectileMovement_.GetTypeInfo() == nullptr)
		{
			return;
		}

		ProjectileMovement_.Method(
			"const USceneComponent GetHomingTargetComponent() const",
			&FAngelscriptUProjectileMovementComponentBinds::GetHomingTargetComponent);
		ProjectileMovement_.Method(
			"void SetHomingTargetComponent(USceneComponent HomingTargetComponent)",
			&FAngelscriptUProjectileMovementComponentBinds::SetHomingTargetComponent);
	});

#include "GameFramework/ProjectileMovementComponent.h"

const USceneComponent* FAngelscriptUProjectileMovementComponentBinds::GetHomingTargetComponent(
	const UProjectileMovementComponent* Component)
{
	return Component->HomingTargetComponent.Get();
}

void FAngelscriptUProjectileMovementComponentBinds::SetHomingTargetComponent(
	UProjectileMovementComponent* Component,
	USceneComponent* HomingTargetComponent)
{
	Component->HomingTargetComponent = HomingTargetComponent;
}

// Match the native float storage independently of the script's float alias.
AS_FORCE_LINK const FAngelscriptBind Bind_UProjectileMovementComponent_NativeProperties(
    TEXT("UProjectileMovementComponent.NativeProperties"),
    EAngelscriptBindPhase::PostReflectionBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Component = Binds.ExistingClassForTarget("UProjectileMovementComponent");
        Component.Property("float32 InitialSpeed", &UProjectileMovementComponent::InitialSpeed);
        Component.Property("float32 MaxSpeed", &UProjectileMovementComponent::MaxSpeed);
        Component.Property("float32 Bounciness", &UProjectileMovementComponent::Bounciness);
        Component.Property("float32 ProjectileGravityScale", &UProjectileMovementComponent::ProjectileGravityScale);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UProjectileMovementComponent() { return 1; } }
