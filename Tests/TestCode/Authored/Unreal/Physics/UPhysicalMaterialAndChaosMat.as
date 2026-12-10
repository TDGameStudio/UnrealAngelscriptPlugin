/**
 * @summary Covers UPhysicalMaterial explicit read-only properties and UChaosPhysicalMaterial default physical parameters.
 * @topic Unreal, Physics, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin physical-material-explicit-properties
 * @summary Verifies default Friction, Restitution, and Density read-only properties on a transient UPhysicalMaterial.
 */
int VerifyGroup()
{
	UPhysicalMaterial PhysMat = Cast<UPhysicalMaterial>(
		NewObject(GetTransientPackage(), UPhysicalMaterial::StaticClass()));
	if (PhysMat == nullptr)
	{
		return 1;
	}

	float32 Friction = PhysMat.Friction;
	float32 Restitution = PhysMat.Restitution;
	float32 Density = PhysMat.Density;

	if (Friction < 0.0f)
	{
		return 2;
	}
	if (Restitution < 0.0f)
	{
		return 3;
	}
	if (Density <= 0.0f)
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin chaos-physical-material-defaults
 * @summary Verifies friction, restitution, ether drag, and sleeping velocity threshold properties on UChaosPhysicalMaterial.
 */
int VerifyGroup()
{
	UChaosPhysicalMaterial ChaosMat = Cast<UChaosPhysicalMaterial>(
		NewObject(GetTransientPackage(), UChaosPhysicalMaterial::StaticClass()));
	if (ChaosMat == nullptr)
	{
		return 1;
	}

	if (ChaosMat.Friction < 0.0f)
	{
		return 2;
	}
	if (ChaosMat.StaticFriction < 0.0f)
	{
		return 3;
	}
	if (ChaosMat.Restitution < 0.0f)
	{
		return 4;
	}
	if (ChaosMat.LinearEtherDrag < 0.0f)
	{
		return 5;
	}
	if (ChaosMat.AngularEtherDrag < 0.0f)
	{
		return 6;
	}
	if (ChaosMat.SleepingLinearVelocityThreshold < 0.0f)
	{
		return 7;
	}

	return 0;
}
/** @end */
