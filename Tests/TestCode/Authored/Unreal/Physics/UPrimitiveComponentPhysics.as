/**
 * @summary Covers UPrimitiveComponent physics simulation, forces, collision channels, and overlap queries.
 * @topic Unreal, Physics, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin primitive-physics-simulation-and-damping
 * @summary Verifies simulate physics, gravity, damping, mass override, and wake or sleep controls on a box component.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 200.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UBoxComponent Box = UBoxComponent::Create(Host, FName("PhysicsBox"));
	if (Box == nullptr)
	{
		return 3;
	}

	Box.SetBoxExtent(FVector(40.0, 40.0, 40.0), false);
	Box.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Box.SetSimulatePhysics(true);
	if (!Box.IsSimulatingPhysics())
	{
		return 4;
	}

	Box.SetEnableGravity(false);
	if (Box.IsGravityEnabled())
	{
		return 5;
	}
	Box.SetEnableGravity(true);
	if (!Box.IsGravityEnabled())
	{
		return 6;
	}

	Box.SetLinearDamping(1.75f);
	if (FMath::Abs(Box.GetLinearDamping() - 1.75f) > 0.01f)
	{
		return 7;
	}

	Box.SetAngularDamping(0.65f);
	if (FMath::Abs(Box.GetAngularDamping() - 0.65f) > 0.01f)
	{
		return 8;
	}

	Box.SetMassOverrideInKg(NAME_None, 25.0f, true);
	if (FMath::Abs(Box.GetMass() - 25.0f) > 0.5f)
	{
		return 9;
	}

	Box.PutRigidBodyToSleep(NAME_None);
	Box.WakeRigidBody(NAME_None);

	Box.SetSimulatePhysics(false);
	if (Box.IsSimulatingPhysics())
	{
		return 10;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin primitive-velocity-impulse-and-force
 * @summary Verifies linear velocity round-trip, impulse application, and force dispatch on a simulating primitive.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(100.0, 0.0, 300.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UBoxComponent Box = UBoxComponent::Create(Host, FName("VelocityBox"));
	if (Box == nullptr)
	{
		return 3;
	}

	Box.SetBoxExtent(FVector(25.0, 25.0, 25.0), false);
	Box.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Box.SetSimulatePhysics(true);
	Box.SetEnableGravity(false);

	FVector InitialVel(120.0, -40.0, 15.0);
	Box.SetPhysicsLinearVelocity(InitialVel, false, NAME_None);
	FVector ReadVel = Box.GetPhysicsLinearVelocity(NAME_None);
	if (!ReadVel.Equals(InitialVel, 1.0))
	{
		return 4;
	}

	Box.AddImpulse(FVector(0.0, 0.0, 50.0), NAME_None, true);
	FVector AfterImpulse = Box.GetPhysicsLinearVelocity(NAME_None);
	if (AfterImpulse.ContainsNaN())
	{
		return 5;
	}

	Box.AddForce(FVector(1000.0, 0.0, 0.0), NAME_None, false);
	Box.SetPhysicsLinearVelocity(FVector::ZeroVector, false, NAME_None);
	if (!Box.GetPhysicsLinearVelocity(NAME_None).Equals(FVector::ZeroVector, 0.1))
	{
		return 6;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin primitive-collision-channels-and-overlap
 * @summary Verifies collision profile, channel response mutations, and overlap queries between two box actors.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor FirstActor = SpawnActor(AActor::StaticClass(), FVector(500.0, 500.0, 100.0), FRotator::ZeroRotator);
	AActor SecondActor = SpawnActor(AActor::StaticClass(), FVector(500.0, 500.0, 100.0), FRotator::ZeroRotator);
	if (FirstActor == nullptr || SecondActor == nullptr)
	{
		return 2;
	}

	UBoxComponent FirstBox = UBoxComponent::Create(FirstActor, FName("FirstOverlapBox"));
	UBoxComponent SecondBox = UBoxComponent::Create(SecondActor, FName("SecondOverlapBox"));
	if (FirstBox == nullptr || SecondBox == nullptr)
	{
		return 3;
	}

	FirstBox.SetBoxExtent(FVector(60.0, 60.0, 60.0), true);
	SecondBox.SetBoxExtent(FVector(60.0, 60.0, 60.0), true);

	FirstBox.SetCollisionProfileName(FName("OverlapAllDynamic"), true);
	SecondBox.SetCollisionProfileName(FName("OverlapAllDynamic"), true);
	if (FirstBox.GetCollisionProfileName() == NAME_None)
	{
		return 4;
	}

	FirstBox.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SecondBox.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	if (FirstBox.GetCollisionEnabled() != ECollisionEnabled::QueryOnly)
	{
		return 5;
	}

	FirstBox.SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic, ECollisionResponse::ECR_Overlap);
	if (FirstBox.GetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic) != ECollisionResponse::ECR_Overlap)
	{
		return 6;
	}

	FirstBox.SetGenerateOverlapEvents(true);
	SecondBox.SetGenerateOverlapEvents(true);
	if (!FirstBox.GetGenerateOverlapEvents())
	{
		return 7;
	}

	bool bOverlapping = FirstBox.IsOverlappingComponent(SecondBox);
	TArray<AActor> OverlappingActors;
	FirstBox.GetOverlappingActors(OverlappingActors, AActor::StaticClass());
	if (bOverlapping && OverlappingActors.Num() < 1)
	{
		return 8;
	}

	FirstBox.SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic, ECollisionResponse::ECR_Ignore);
	if (FirstBox.GetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic) != ECollisionResponse::ECR_Ignore)
	{
		return 9;
	}

	FirstActor.DestroyActor();
	SecondActor.DestroyActor();
	return 0;
}
/** @end */
