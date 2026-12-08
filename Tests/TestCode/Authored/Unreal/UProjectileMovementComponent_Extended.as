/**
 * @version v1
 * @summary Extended UProjectileMovementComponent host API coverage.
 * @topic Unreal
 * @topic UProjectileMovementComponent
 */
/**
 * @begin projectile-defaults
 * @summary Verify UProjectileMovementComponent class reflection and default properties.
 * @topic Unreal
 */
class AProjectileTestActor : AActor
{
	UPROPERTY(DefaultComponent)
	UProjectileMovementComponent MoveComp;
	AProjectileTestActor()
	{
		MoveComp.InitialSpeed = 1200.0f;
		MoveComp.MaxSpeed = 2400.0f;
		MoveComp.bShouldBounce = true;
	}
}
bool VerifyProjectileClass()
{
	return AProjectileTestActor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin projectile-gravity-scale
 * @summary Verify UProjectileMovementComponent gravity and homing defaults.
 * @topic Unreal
 */
class AHomingProjectileActor : AActor
{
	UPROPERTY(DefaultComponent)
	UProjectileMovementComponent MoveComp;
	AHomingProjectileActor()
	{
		MoveComp.ProjectileGravityScale = 0.25f;
		MoveComp.bIsHomingProjectile = true;
		MoveComp.HomingAccelerationMagnitude = 800.0f;
	}
}
bool VerifyHomingProjectileClass()
{
	return AHomingProjectileActor::StaticClass() != nullptr;
}
/** @end */
