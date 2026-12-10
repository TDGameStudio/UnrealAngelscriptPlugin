/**
 * @summary Covers UConstraintInstanceBlueprintLibrary behavior flags, projection, linear and angular limits, and motor drives.
 * @topic Unreal, Physics, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin constraint-library-behavior-and-projection
 * @summary Verifies collision disable, projection params, parent dominates, mass conditioning, and attached body names.
 */
int VerifyGroup()
{
	UPhysicsConstraintComponent Constraint = Cast<UPhysicsConstraintComponent>(
		NewObject(GetTransientPackage(), UPhysicsConstraintComponent::StaticClass()));
	if (Constraint == nullptr)
	{
		return 1;
	}

	FConstraintInstanceAccessor Accessor = Constraint.GetConstraint();

	FName ParentBody = FName("Sentinel");
	FName ChildBody = FName("Sentinel");
	UConstraintInstanceBlueprintLibrary::GetAttachedBodyNames(Accessor, ParentBody, ChildBody);
	if (ParentBody != NAME_None || ChildBody != NAME_None)
	{
		return 2;
	}

	UConstraintInstanceBlueprintLibrary::SetDisableCollision(Accessor, true);
	if (!UConstraintInstanceBlueprintLibrary::GetDisableCollsion(Accessor))
	{
		return 3;
	}
	UConstraintInstanceBlueprintLibrary::SetDisableCollision(Accessor, false);
	if (UConstraintInstanceBlueprintLibrary::GetDisableCollsion(Accessor))
	{
		return 4;
	}

	UConstraintInstanceBlueprintLibrary::SetProjectionParams(Accessor, true, 0.85f, 0.45f);
	bool bProjection = false;
	float32 LinearAlpha = 0.0f;
	float32 AngularAlpha = 0.0f;
	UConstraintInstanceBlueprintLibrary::GetProjectionParams(Accessor, bProjection, LinearAlpha, AngularAlpha);
	if (!bProjection)
	{
		return 5;
	}
	if (FMath::Abs(LinearAlpha - 0.85f) > 0.01f || FMath::Abs(AngularAlpha - 0.45f) > 0.01f)
	{
		return 6;
	}

	UConstraintInstanceBlueprintLibrary::SetParentDominates(Accessor, true);
	if (!UConstraintInstanceBlueprintLibrary::GetParentDominates(Accessor))
	{
		return 7;
	}

	UConstraintInstanceBlueprintLibrary::SetMassConditioningEnabled(Accessor, false);
	if (UConstraintInstanceBlueprintLibrary::GetMassConditioningEnabled(Accessor))
	{
		return 8;
	}
	UConstraintInstanceBlueprintLibrary::SetMassConditioningEnabled(Accessor, true);
	if (!UConstraintInstanceBlueprintLibrary::GetMassConditioningEnabled(Accessor))
	{
		return 9;
	}

	return 0;
}
/** @end */

/**
 * @begin constraint-library-linear-and-angular-limits
 * @summary Verifies linear and angular limit round-trips, soft limit parameters, and breakable thresholds.
 */
int VerifyGroup()
{
	UPhysicsConstraintComponent Constraint = Cast<UPhysicsConstraintComponent>(
		NewObject(GetTransientPackage(), UPhysicsConstraintComponent::StaticClass()));
	if (Constraint == nullptr)
	{
		return 1;
	}

	FConstraintInstanceAccessor Accessor = Constraint.GetConstraint();

	UConstraintInstanceBlueprintLibrary::SetLinearLimits(
		Accessor,
		ELinearConstraintMotion::LCM_Limited,
		ELinearConstraintMotion::LCM_Locked,
		ELinearConstraintMotion::LCM_Free,
		75.0f);

	ELinearConstraintMotion XMotion = ELinearConstraintMotion::LCM_Free;
	ELinearConstraintMotion YMotion = ELinearConstraintMotion::LCM_Free;
	ELinearConstraintMotion ZMotion = ELinearConstraintMotion::LCM_Locked;
	float32 LinearLimit = 0.0f;
	UConstraintInstanceBlueprintLibrary::GetLinearLimits(Accessor, XMotion, YMotion, ZMotion, LinearLimit);
	if (XMotion != ELinearConstraintMotion::LCM_Limited || YMotion != ELinearConstraintMotion::LCM_Locked || ZMotion != ELinearConstraintMotion::LCM_Free)
	{
		return 2;
	}
	if (FMath::Abs(LinearLimit - 75.0f) > 0.01f)
	{
		return 3;
	}

	UConstraintInstanceBlueprintLibrary::SetLinearSoftLimitParams(Accessor, true, 120.0f, 12.0f, 0.25f, 3.5f);
	bool bSoftLinear = false;
	float32 LinStiff = 0.0f;
	float32 LinDamp = 0.0f;
	float32 LinRest = 0.0f;
	float32 LinContact = 0.0f;
	UConstraintInstanceBlueprintLibrary::GetLinearSoftLimitParams(Accessor, bSoftLinear, LinStiff, LinDamp, LinRest, LinContact);
	if (!bSoftLinear || FMath::Abs(LinStiff - 120.0f) > 0.01f || FMath::Abs(LinDamp - 12.0f) > 0.01f)
	{
		return 4;
	}

	UConstraintInstanceBlueprintLibrary::SetLinearBreakable(Accessor, true, 5000.0f);
	bool bLinBreak = false;
	float32 LinThreshold = 0.0f;
	UConstraintInstanceBlueprintLibrary::GetLinearBreakable(Accessor, bLinBreak, LinThreshold);
	if (!bLinBreak || FMath::Abs(LinThreshold - 5000.0f) > 0.1f)
	{
		return 5;
	}

	UConstraintInstanceBlueprintLibrary::SetAngularLimits(
		Accessor,
		EAngularConstraintMotion::ACM_Limited,
		40.0f,
		EAngularConstraintMotion::ACM_Limited,
		55.0f,
		EAngularConstraintMotion::ACM_Locked,
		0.0f);

	EAngularConstraintMotion Swing1 = EAngularConstraintMotion::ACM_Free;
	EAngularConstraintMotion Swing2 = EAngularConstraintMotion::ACM_Free;
	EAngularConstraintMotion Twist = EAngularConstraintMotion::ACM_Free;
	float32 Swing1Ang = 0.0f;
	float32 Swing2Ang = 0.0f;
	float32 TwistAng = 0.0f;
	UConstraintInstanceBlueprintLibrary::GetAngularLimits(Accessor, Swing1, Swing1Ang, Swing2, Swing2Ang, Twist, TwistAng);
	if (Swing1 != EAngularConstraintMotion::ACM_Limited || FMath::Abs(Swing1Ang - 40.0f) > 0.01f)
	{
		return 6;
	}
	if (Swing2 != EAngularConstraintMotion::ACM_Limited || FMath::Abs(Swing2Ang - 55.0f) > 0.01f)
	{
		return 7;
	}
	if (Twist != EAngularConstraintMotion::ACM_Locked)
	{
		return 8;
	}

	UConstraintInstanceBlueprintLibrary::SetAngularBreakable(Accessor, true, 2500.0f);
	bool bAngBreak = false;
	float32 AngThreshold = 0.0f;
	UConstraintInstanceBlueprintLibrary::GetAngularBreakable(Accessor, bAngBreak, AngThreshold);
	if (!bAngBreak || FMath::Abs(AngThreshold - 2500.0f) > 0.1f)
	{
		return 9;
	}

	return 0;
}
/** @end */

/**
 * @begin constraint-library-linear-and-angular-motors
 * @summary Verifies linear position and velocity drives, drive strength parameters, and angular orientation drive toggles.
 */
int VerifyGroup()
{
	UPhysicsConstraintComponent Constraint = Cast<UPhysicsConstraintComponent>(
		NewObject(GetTransientPackage(), UPhysicsConstraintComponent::StaticClass()));
	if (Constraint == nullptr)
	{
		return 1;
	}

	FConstraintInstanceAccessor Accessor = Constraint.GetConstraint();

	UConstraintInstanceBlueprintLibrary::SetLinearPositionDrive(Accessor, true, true, false);
	bool bPosX = false;
	bool bPosY = false;
	bool bPosZ = true;
	UConstraintInstanceBlueprintLibrary::GetLinearPositionDrive(Accessor, bPosX, bPosY, bPosZ);
	if (!bPosX || !bPosY || bPosZ)
	{
		return 2;
	}

	UConstraintInstanceBlueprintLibrary::SetLinearVelocityDrive(Accessor, false, true, true);
	bool bVelX = true;
	bool bVelY = false;
	bool bVelZ = false;
	UConstraintInstanceBlueprintLibrary::GetLinearVelocityDrive(Accessor, bVelX, bVelY, bVelZ);
	if (bVelX || !bVelY || !bVelZ)
	{
		return 3;
	}

	FVector PosTarget(10.0, -20.0, 30.0);
	UConstraintInstanceBlueprintLibrary::SetLinearPositionTarget(Accessor, PosTarget);
	FVector ReadPos = FVector::ZeroVector;
	UConstraintInstanceBlueprintLibrary::GetLinearPositionTarget(Accessor, ReadPos);
	if (!ReadPos.Equals(PosTarget, 0.01))
	{
		return 4;
	}

	FVector VelTarget(5.0, 15.0, -25.0);
	UConstraintInstanceBlueprintLibrary::SetLinearVelocityTarget(Accessor, VelTarget);
	FVector ReadVel = FVector::ZeroVector;
	UConstraintInstanceBlueprintLibrary::GetLinearVelocityTarget(Accessor, ReadVel);
	if (!ReadVel.Equals(VelTarget, 0.01))
	{
		return 5;
	}

	UConstraintInstanceBlueprintLibrary::SetLinearDriveParams(Accessor, 300.0f, 35.0f, 1200.0f);
	float32 PosStr = 0.0f;
	float32 VelStr = 0.0f;
	float32 ForceLim = 0.0f;
	UConstraintInstanceBlueprintLibrary::GetLinearDriveParams(Accessor, PosStr, VelStr, ForceLim);
	if (FMath::Abs(PosStr - 300.0f) > 0.01f || FMath::Abs(VelStr - 35.0f) > 0.01f || FMath::Abs(ForceLim - 1200.0f) > 0.01f)
	{
		return 6;
	}

	UConstraintInstanceBlueprintLibrary::SetOrientationDriveTwistAndSwing(Accessor, true, false);
	bool bTwistDrive = false;
	bool bSwingDrive = true;
	UConstraintInstanceBlueprintLibrary::GetOrientationDriveTwistAndSwing(Accessor, bTwistDrive, bSwingDrive);
	if (!bTwistDrive || bSwingDrive)
	{
		return 7;
	}

	UConstraintInstanceBlueprintLibrary::SetContactTransferScale(Accessor, 0.75f);
	float32 TransferScale = 0.0f;
	UConstraintInstanceBlueprintLibrary::GetContactTransferScale(Accessor, TransferScale);
	if (FMath::Abs(TransferScale - 0.75f) > 0.01f)
	{
		return 8;
	}

	return 0;
}
/** @end */
