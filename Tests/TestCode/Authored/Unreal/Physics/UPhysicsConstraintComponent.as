/**
 * @summary Covers all 11 explicit UPhysicsConstraintComponent bindings for constrained pairs, limits, drives, and breaking.
 * @topic Unreal, Physics, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin constraint-bind-and-query-components
 * @summary Verifies SetConstrainedComponents and GetConstrainedComponents between two registered box components.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 150.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UBoxComponent AnchorBox = UBoxComponent::Create(Host, FName("AnchorBox"));
	UBoxComponent SwingingBox = UBoxComponent::Create(Host, FName("SwingingBox"));
	UPhysicsConstraintComponent Constraint = UPhysicsConstraintComponent::Create(Host, FName("JointConstraint"));
	if (AnchorBox == nullptr || SwingingBox == nullptr || Constraint == nullptr)
	{
		return 3;
	}

	AnchorBox.SetBoxExtent(FVector(20.0, 20.0, 20.0), false);
	SwingingBox.SetBoxExtent(FVector(20.0, 20.0, 20.0), false);
	AnchorBox.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SwingingBox.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SwingingBox.SetSimulatePhysics(true);

	Constraint.SetConstrainedComponents(AnchorBox, NAME_None, SwingingBox, NAME_None);

	UPrimitiveComponent OutComp1 = nullptr;
	FName OutBone1 = NAME_None;
	UPrimitiveComponent OutComp2 = nullptr;
	FName OutBone2 = NAME_None;
	Constraint.GetConstrainedComponents(OutComp1, OutBone1, OutComp2, OutBone2);

	if (OutComp1 != AnchorBox)
	{
		return 4;
	}
	if (OutComp2 != SwingingBox)
	{
		return 5;
	}
	if (OutBone1 != NAME_None || OutBone2 != NAME_None)
	{
		return 6;
	}

	Constraint.BreakConstraint();
	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin constraint-linear-and-angular-limits
 * @summary Verifies linear X, Y, Z limits and angular swing and twist limit setters on a physics constraint.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(0.0, 100.0, 150.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UBoxComponent BodyA = UBoxComponent::Create(Host, FName("LimitBodyA"));
	UBoxComponent BodyB = UBoxComponent::Create(Host, FName("LimitBodyB"));
	UPhysicsConstraintComponent Constraint = UPhysicsConstraintComponent::Create(Host, FName("LimitConstraint"));
	if (BodyA == nullptr || BodyB == nullptr || Constraint == nullptr)
	{
		return 3;
	}

	Constraint.SetConstrainedComponents(BodyA, NAME_None, BodyB, NAME_None);

	Constraint.SetLinearXLimit(ELinearConstraintMotion::LCM_Limited, 45.0f);
	Constraint.SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
	Constraint.SetLinearZLimit(ELinearConstraintMotion::LCM_Free, 100.0f);

	Constraint.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Limited, 30.0f);
	Constraint.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
	Constraint.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Limited, 60.0f);

	FConstraintInstanceAccessor Accessor = Constraint.GetConstraint();
	ELinearConstraintMotion XMotion = ELinearConstraintMotion::LCM_Free;
	ELinearConstraintMotion YMotion = ELinearConstraintMotion::LCM_Free;
	ELinearConstraintMotion ZMotion = ELinearConstraintMotion::LCM_Free;
	float32 LinearLimit = 0.0f;
	UConstraintInstanceBlueprintLibrary::GetLinearLimits(Accessor, XMotion, YMotion, ZMotion, LinearLimit);
	if (XMotion != ELinearConstraintMotion::LCM_Limited)
	{
		return 4;
	}
	if (YMotion != ELinearConstraintMotion::LCM_Locked)
	{
		return 5;
	}
	if (ZMotion != ELinearConstraintMotion::LCM_Free)
	{
		return 6;
	}

	EAngularConstraintMotion Swing1 = EAngularConstraintMotion::ACM_Free;
	EAngularConstraintMotion Swing2 = EAngularConstraintMotion::ACM_Free;
	EAngularConstraintMotion Twist = EAngularConstraintMotion::ACM_Free;
	float32 Swing1Angle = 0.0f;
	float32 Swing2Angle = 0.0f;
	float32 TwistAngle = 0.0f;
	UConstraintInstanceBlueprintLibrary::GetAngularLimits(Accessor, Swing1, Swing1Angle, Swing2, Swing2Angle, Twist, TwistAngle);
	if (Swing1 != EAngularConstraintMotion::ACM_Limited || FMath::Abs(Swing1Angle - 30.0f) > 0.1f)
	{
		return 7;
	}
	if (Swing2 != EAngularConstraintMotion::ACM_Locked)
	{
		return 8;
	}
	if (Twist != EAngularConstraintMotion::ACM_Limited || FMath::Abs(TwistAngle - 60.0f) > 0.1f)
	{
		return 9;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin constraint-linear-position-drive-and-break
 * @summary Verifies SetLinearPositionDrive, SetLinearPositionTarget, and BreakConstraint on a live constraint component.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(0.0, 200.0, 150.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UBoxComponent BodyA = UBoxComponent::Create(Host, FName("DriveBodyA"));
	UBoxComponent BodyB = UBoxComponent::Create(Host, FName("DriveBodyB"));
	UPhysicsConstraintComponent Constraint = UPhysicsConstraintComponent::Create(Host, FName("DriveConstraint"));
	if (BodyA == nullptr || BodyB == nullptr || Constraint == nullptr)
	{
		return 3;
	}

	Constraint.SetConstrainedComponents(BodyA, NAME_None, BodyB, NAME_None);
	Constraint.SetLinearPositionDrive(true, false, true);

	FVector TargetPos(12.0, 24.0, 36.0);
	Constraint.SetLinearPositionTarget(TargetPos);

	FConstraintInstanceAccessor Accessor = Constraint.GetConstraint();
	bool bDriveX = false;
	bool bDriveY = true;
	bool bDriveZ = false;
	UConstraintInstanceBlueprintLibrary::GetLinearPositionDrive(Accessor, bDriveX, bDriveY, bDriveZ);
	if (!bDriveX || bDriveY || !bDriveZ)
	{
		return 4;
	}

	FVector ReadTarget = FVector::ZeroVector;
	UConstraintInstanceBlueprintLibrary::GetLinearPositionTarget(Accessor, ReadTarget);
	if (!ReadTarget.Equals(TargetPos, 0.01))
	{
		return 5;
	}

	Constraint.BreakConstraint();
	Host.DestroyActor();
	return 0;
}
/** @end */
