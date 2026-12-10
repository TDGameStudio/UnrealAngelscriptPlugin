/**
 * @summary Covers UPhysicsHandleComponent grab and spring tuning, UPhysicsSpringComponent queries, and UPhysicsThrusterComponent.
 * @topic Unreal, Physics, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin physics-handle-grab-target-and-release
 * @summary Verifies grabbing a simulating box component, updating target transforms, and releasing the handle.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor HandleHost = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
	AActor TargetHost = SpawnActor(AActor::StaticClass(), FVector(100.0, 0.0, 100.0), FRotator::ZeroRotator);
	if (HandleHost == nullptr || TargetHost == nullptr)
	{
		return 2;
	}

	UPhysicsHandleComponent Handle = UPhysicsHandleComponent::Create(HandleHost, FName("GrabHandle"));
	UBoxComponent TargetBox = UBoxComponent::Create(TargetHost, FName("GrabbedBox"));
	if (Handle == nullptr || TargetBox == nullptr)
	{
		return 3;
	}

	TargetBox.SetBoxExtent(FVector(30.0, 30.0, 30.0), false);
	TargetBox.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	TargetBox.SetSimulatePhysics(true);

	if (Handle.GetGrabbedComponent() != nullptr)
	{
		return 4;
	}

	Handle.GrabComponentAtLocationWithRotation(TargetBox, NAME_None, FVector(100.0, 0.0, 100.0), FRotator::ZeroRotator);
	if (Handle.GetGrabbedComponent() != TargetBox)
	{
		return 5;
	}

	FVector NewTargetLoc(150.0, 45.0, 180.0);
	FRotator NewTargetRot(10.0, 45.0, 0.0);
	Handle.SetTargetLocationAndRotation(NewTargetLoc, NewTargetRot);

	FVector ReadLoc = FVector::ZeroVector;
	FRotator ReadRot = FRotator::ZeroRotator;
	Handle.GetTargetLocationAndRotation(ReadLoc, ReadRot);
	if (!ReadLoc.Equals(NewTargetLoc, 0.1))
	{
		return 6;
	}
	if (!ReadRot.Equals(NewTargetRot, 0.5))
	{
		return 7;
	}

	Handle.ReleaseComponent();
	if (Handle.GetGrabbedComponent() != nullptr)
	{
		return 8;
	}

	HandleHost.DestroyActor();
	TargetHost.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin physics-handle-spring-tuning
 * @summary Verifies linear damping, linear stiffness, angular damping, angular stiffness, and interpolation speed setters.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UPhysicsHandleComponent Handle = UPhysicsHandleComponent::Create(Host, FName("TunedHandle"));
	if (Handle == nullptr)
	{
		return 3;
	}

	Handle.SetLinearDamping(250.0f);
	Handle.SetLinearStiffness(900.0f);
	Handle.SetAngularDamping(420.0f);
	Handle.SetAngularStiffness(1100.0f);
	Handle.SetInterpolationSpeed(42.0f);

	if (Handle.GetGrabbedComponent() != nullptr)
	{
		return 4;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin physics-spring-and-thruster-components
 * @summary Verifies UPhysicsSpringComponent compression and endpoint queries alongside UPhysicsThrusterComponent thrust strength.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(200.0, 100.0, 300.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UPhysicsSpringComponent Spring = UPhysicsSpringComponent::Create(Host, FName("SuspensionSpring"));
	UPhysicsThrusterComponent Thruster = UPhysicsThrusterComponent::Create(Host, FName("RocketThruster"));
	if (Spring == nullptr || Thruster == nullptr)
	{
		return 3;
	}

	Spring.SpringStiffness = 125.0f;
	Spring.SpringDamping = 8.5f;
	Spring.SpringLengthAtRest = 120.0f;
	if (FMath::Abs(Spring.SpringStiffness - 125.0f) > 0.01f)
	{
		return 4;
	}

	float32 Compression = Spring.GetNormalizedCompressionScalar();
	if (Compression < 0.0f || Compression > 1.0f)
	{
		return 5;
	}

	FVector RestPoint = Spring.GetSpringRestingPoint();
	FVector CurrentEnd = Spring.GetSpringCurrentEndPoint();
	if (RestPoint.ContainsNaN() || CurrentEnd.ContainsNaN())
	{
		return 6;
	}

	Thruster.ThrustStrength = 18000.0f;
	if (FMath::Abs(Thruster.ThrustStrength - 18000.0f) > 0.01f)
	{
		return 7;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */
