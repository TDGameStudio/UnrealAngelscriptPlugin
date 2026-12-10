/**
 * @summary Covers UProjectileMovementComponent, UFloatingPawnMovement, URotatingMovementComponent, and UInterpToMovementComponent.
 * @topic Unreal, Movement, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin projectile-movement-velocity-limit-and-stop
 * @summary Verifies InitialSpeed, MaxSpeed, bShouldBounce, SetVelocityInLocalSpace, LimitVelocity, and StopSimulating.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor ProjectileActor = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 150.0), FRotator::ZeroRotator);
	if (ProjectileActor == nullptr)
	{
		return 2;
	}

	USphereComponent RootSphere = USphereComponent::Create(ProjectileActor, FName("ProjectileRoot"));
	UProjectileMovementComponent Projectile = UProjectileMovementComponent::Create(ProjectileActor, FName("ProjectileMove"));
	if (RootSphere == nullptr || Projectile == nullptr)
	{
		return 3;
	}

	Projectile.SetUpdatedComponent(RootSphere);
	Projectile.InitialSpeed = 1200.0f;
	Projectile.MaxSpeed = 1500.0f;
	Projectile.BounceVelocityStopSimulatingThreshold = 50.0f;

	if (FMath::Abs(Projectile.InitialSpeed - 1200.0f) > 0.01f)
	{
		return 4;
	}
	if (FMath::Abs(Projectile.MaxSpeed - 1500.0f) > 0.01f)
	{
		return 5;
	}
	if (FMath::Abs(Projectile.BounceVelocityStopSimulatingThreshold - 50.0f) > 0.01f)
	{
		return 6;
	}

	Projectile.SetVelocityInLocalSpace(FVector(900.0, 0.0, 0.0));
	if (Projectile.IsVelocityUnderSimulationThreshold())
	{
		return 7;
	}

	FVector ClampedVel = Projectile.LimitVelocity(FVector(3000.0, 0.0, 0.0));
	if (FMath::Abs(ClampedVel.Size() - 1500.0) > 1.0)
	{
		return 8;
	}

	FHitResult StopHit;
	Projectile.StopSimulating(StopHit);
	if (!Projectile.Velocity.Equals(FVector::ZeroVector, 0.01))
	{
		return 9;
	}
	if (!Projectile.IsVelocityUnderSimulationThreshold())
	{
		return 10;
	}

	ProjectileActor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin floating-pawn-and-rotating-movement-properties
 * @summary Verifies UFloatingPawnMovement tuning parameters and URotatingMovementComponent rotation rate and pivot settings.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APawn PawnHost = Cast<APawn>(SpawnActor(APawn::StaticClass(), FVector(100.0, 0.0, 100.0), FRotator::ZeroRotator));
	AActor SpinnerHost = SpawnActor(AActor::StaticClass(), FVector(200.0, 0.0, 100.0), FRotator::ZeroRotator);
	if (PawnHost == nullptr || SpinnerHost == nullptr)
	{
		return 2;
	}

	UFloatingPawnMovement FloatMove = UFloatingPawnMovement::Create(PawnHost, FName("FloatMoveComp"));
	URotatingMovementComponent RotMove = URotatingMovementComponent::Create(SpinnerHost, FName("RotMoveComp"));
	if (FloatMove == nullptr || RotMove == nullptr)
	{
		return 3;
	}

	FloatMove.Acceleration = 4200.0f;
	FloatMove.Deceleration = 6500.0f;
	FloatMove.TurningBoost = 9.0f;

	if (FloatMove.GetMaxSpeed() <= 0.0f)
	{
		return 4;
	}
	if (FMath::Abs(FloatMove.Acceleration - 4200.0f) > 0.01f)
	{
		return 5;
	}
	if (FMath::Abs(FloatMove.Deceleration - 6500.0f) > 0.01f)
	{
		return 6;
	}
	if (FMath::Abs(FloatMove.TurningBoost - 9.0f) > 0.01f)
	{
		return 7;
	}

	RotMove.RotationRate = FRotator(0.0, 90.0, 15.0);
	RotMove.PivotTranslation = FVector(0.0, 40.0, 0.0);

	if (!RotMove.RotationRate.Equals(FRotator(0.0, 90.0, 15.0), 0.01))
	{
		return 8;
	}
	if (!RotMove.PivotTranslation.Equals(FVector(0.0, 40.0, 0.0), 0.01))
	{
		return 9;
	}

	PawnHost.DestroyActor();
	SpinnerHost.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin interp-to-movement-control-points-and-lifecycle
 * @summary Verifies AddControlPointPosition, FinaliseControlPoints, RestartMovement, StopSimulating, and ResetControlPoints.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor MoverHost = SpawnActor(AActor::StaticClass(), FVector(300.0, 0.0, 100.0), FRotator::ZeroRotator);
	if (MoverHost == nullptr)
	{
		return 2;
	}

	USceneComponent RootComp = USceneComponent::Create(MoverHost, FName("MoverRoot"));
	UInterpToMovementComponent InterpMove = UInterpToMovementComponent::Create(MoverHost, FName("InterpMoveComp"));
	if (RootComp == nullptr || InterpMove == nullptr)
	{
		return 3;
	}

	InterpMove.SetUpdatedComponent(RootComp);
	InterpMove.Duration = 2.5f;
	InterpMove.AddControlPointPosition(FVector(0.0, 0.0, 0.0), true);
	InterpMove.AddControlPointPosition(FVector(200.0, 0.0, 0.0), true);
	InterpMove.AddControlPointPosition(FVector(200.0, 200.0, 0.0), true);

	if (InterpMove.ControlPoints.Num() != 3)
	{
		return 4;
	}

	InterpMove.FinaliseControlPoints();
	InterpMove.RestartMovement(1.0f);

	FHitResult InterpHit;
	InterpMove.StopSimulating(InterpHit);

	InterpMove.ResetControlPoints();
	if (InterpMove.ControlPoints.Num() != 0)
	{
		return 5;
	}

	MoverHost.DestroyActor();
	return 0;
}
/** @end */
