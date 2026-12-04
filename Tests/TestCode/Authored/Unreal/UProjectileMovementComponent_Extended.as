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
	default MoveComp.InitialSpeed = 1200.0f;
	default MoveComp.MaxSpeed = 2400.0f;
	default MoveComp.bShouldBounce = true;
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
	default MoveComp.ProjectileGravityScale = 0.25f;
	default MoveComp.bIsHomingProjectile = true;
	default MoveComp.HomingAccelerationMagnitude = 800.0f;
}
bool VerifyHomingProjectileClass()
{
	return AHomingProjectileActor::StaticClass() != nullptr;
}
/** @end */
