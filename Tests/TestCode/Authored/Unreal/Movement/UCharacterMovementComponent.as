/**
 * @summary Covers UCharacterMovementComponent explicit properties and methods plus UMovementComponent base queries and constraints.
 * @topic Unreal, Movement, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin character-movement-explicit-properties
 * @summary Verifies all 9 explicit UCharacterMovementComponent properties including walk speed, jump, gravity, friction, and velocity.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ACharacter Character = Cast<ACharacter>(
		SpawnActor(ACharacter::StaticClass(), FVector(0.0, 0.0, 120.0), FRotator::ZeroRotator));
	if (Character == nullptr)
	{
		return 2;
	}

	UCharacterMovementComponent MoveComp = Cast<UCharacterMovementComponent>(Character.GetMovementComponent());
	if (MoveComp == nullptr)
	{
		return 3;
	}

	MoveComp.MaxWalkSpeed = 720.0f;
	MoveComp.JumpZVelocity = 540.0f;
	MoveComp.GravityScale = 1.35f;
	MoveComp.MaxAcceleration = 2400.0f;
	MoveComp.BrakingDecelerationWalking = 1800.0f;
	MoveComp.GroundFriction = 6.5f;
	MoveComp.AirControl = 0.35f;
	MoveComp.Velocity = FVector(150.0, -50.0, 20.0);

	if (FMath::Abs(MoveComp.MaxWalkSpeed - 720.0f) > 0.01f)
	{
		return 4;
	}
	if (FMath::Abs(MoveComp.JumpZVelocity - 540.0f) > 0.01f)
	{
		return 5;
	}
	if (FMath::Abs(MoveComp.GravityScale - 1.35f) > 0.01f)
	{
		return 6;
	}
	if (FMath::Abs(MoveComp.MaxAcceleration - 2400.0f) > 0.01f)
	{
		return 7;
	}
	if (FMath::Abs(MoveComp.BrakingDecelerationWalking - 1800.0f) > 0.01f)
	{
		return 8;
	}
	if (FMath::Abs(MoveComp.GroundFriction - 6.5f) > 0.01f)
	{
		return 9;
	}
	if (FMath::Abs(MoveComp.AirControl - 0.35f) > 0.01f)
	{
		return 10;
	}
	if (!MoveComp.Velocity.Equals(FVector(150.0, -50.0, 20.0), 0.01))
	{
		return 11;
	}

	EMovementMode ModeSnapshot = MoveComp.MovementMode;
	if (ModeSnapshot == EMovementMode::MOVE_MAX)
	{
		return 12;
	}

	Character.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin character-movement-modes-and-queries
 * @summary Verifies SetMovementMode transitions and IsWalking, IsFalling, IsSwimming, IsFlying, and acceleration queries.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ACharacter Character = Cast<ACharacter>(
		SpawnActor(ACharacter::StaticClass(), FVector(100.0, 0.0, 120.0), FRotator::ZeroRotator));
	if (Character == nullptr)
	{
		return 2;
	}

	UCharacterMovementComponent MoveComp = Cast<UCharacterMovementComponent>(Character.GetMovementComponent());
	if (MoveComp == nullptr)
	{
		return 3;
	}

	MoveComp.MaxAcceleration = 2100.0f;
	MoveComp.BrakingDecelerationWalking = 1600.0f;

	MoveComp.SetMovementMode(EMovementMode::MOVE_Walking, 0);
	if (!MoveComp.IsWalking() || MoveComp.MovementMode != EMovementMode::MOVE_Walking)
	{
		return 4;
	}
	if (FMath::Abs(MoveComp.GetMaxAcceleration() - 2100.0f) > 0.01f)
	{
		return 5;
	}
	if (FMath::Abs(MoveComp.GetMaxBrakingDeceleration() - 1600.0f) > 0.01f)
	{
		return 6;
	}

	MoveComp.SetMovementMode(EMovementMode::MOVE_Falling, 0);
	if (!MoveComp.IsFalling() || MoveComp.IsWalking())
	{
		return 7;
	}

	MoveComp.SetMovementMode(EMovementMode::MOVE_Swimming, 0);
	if (!MoveComp.IsSwimming() || MoveComp.IsFalling())
	{
		return 8;
	}

	MoveComp.SetMovementMode(EMovementMode::MOVE_Flying, 0);
	if (!MoveComp.IsFlying() || MoveComp.IsSwimming())
	{
		return 9;
	}

	FVector CurrentAccel = MoveComp.GetCurrentAcceleration();
	if (CurrentAccel.ContainsNaN())
	{
		return 10;
	}

	Character.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin movement-component-base-gravity-speed-and-plane-constraint
 * @summary Verifies GetGravityZ, GetMaxSpeed, IsExceedingMaxSpeed, StopMovementImmediately, and plane constraint axis settings.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ACharacter Character = Cast<ACharacter>(
		SpawnActor(ACharacter::StaticClass(), FVector(200.0, 0.0, 120.0), FRotator::ZeroRotator));
	if (Character == nullptr)
	{
		return 2;
	}

	UCharacterMovementComponent MoveComp = Cast<UCharacterMovementComponent>(Character.GetMovementComponent());
	if (MoveComp == nullptr)
	{
		return 3;
	}

	MoveComp.SetMovementMode(EMovementMode::MOVE_Walking, 0);
	MoveComp.MaxWalkSpeed = 500.0f;

	float32 GravityZ = MoveComp.GetGravityZ();
	if (GravityZ >= 0.0f)
	{
		return 4;
	}

	float32 MaxSpeed = MoveComp.GetMaxSpeed();
	if (FMath::Abs(MaxSpeed - 500.0f) > 0.1f)
	{
		return 5;
	}

	MoveComp.Velocity = FVector(800.0, 0.0, 0.0);
	if (!MoveComp.IsExceedingMaxSpeed(500.0f))
	{
		return 6;
	}

	MoveComp.StopMovementImmediately();
	if (!MoveComp.Velocity.Equals(FVector::ZeroVector, 0.01))
	{
		return 7;
	}
	if (MoveComp.IsExceedingMaxSpeed(500.0f))
	{
		return 8;
	}

	MoveComp.SetPlaneConstraintEnabled(true);
	MoveComp.SetPlaneConstraintAxisSetting(EPlaneConstraintAxisSetting::Z);
	if (MoveComp.GetPlaneConstraintAxisSetting() != EPlaneConstraintAxisSetting::Z)
	{
		return 9;
	}

	Character.DestroyActor();
	return 0;
}
/** @end */
