/**
 * @summary Covers UBoxComponent, USphereComponent, and UCapsuleComponent dimension mutators and unscaled accessors.
 * @topic Unreal, Physics, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin box-component-extent-roundtrip
 * @summary Verifies SetBoxExtent and GetUnscaledBoxExtent preserve axis-specific dimensions on a spawned actor.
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

	UBoxComponent Box = UBoxComponent::Create(Host, FName("TestBoxShape"));
	if (Box == nullptr)
	{
		return 3;
	}

	FVector TargetExtent(35.0, 50.0, 80.0);
	Box.SetBoxExtent(TargetExtent, false);
	FVector ReadExtent = Box.GetUnscaledBoxExtent();
	if (!ReadExtent.Equals(TargetExtent, 0.01))
	{
		return 4;
	}

	FVector UpdatedExtent(120.0, 15.0, 42.5);
	Box.SetBoxExtent(UpdatedExtent, true);
	FVector SecondExtent = Box.GetUnscaledBoxExtent();
	if (!SecondExtent.Equals(UpdatedExtent, 0.01))
	{
		return 5;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin sphere-component-radius-roundtrip
 * @summary Verifies SphereRadius property mutation and GetUnscaledSphereRadius consistency on a sphere component.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(50.0, 0.0, 0.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	USphereComponent Sphere = USphereComponent::Create(Host, FName("TestSphereShape"));
	if (Sphere == nullptr)
	{
		return 3;
	}

	Sphere.SetSphereRadius(64.0f, false);
	if (FMath::Abs(Sphere.GetUnscaledSphereRadius() - 64.0f) > 0.01f)
	{
		return 4;
	}

	Sphere.SetSphereRadius(96.5f, true);
	if (FMath::Abs(Sphere.GetUnscaledSphereRadius() - 96.5f) > 0.01f)
	{
		return 5;
	}
	if (FMath::Abs(Sphere.SphereRadius - 96.5f) > 0.01f)
	{
		return 6;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin capsule-component-size-and-clamping
 * @summary Verifies SetCapsuleSize, GetUnscaledCapsuleRadius, and GetUnscaledCapsuleHalfHeight including half-height clamping.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(100.0, 0.0, 0.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UCapsuleComponent Capsule = UCapsuleComponent::Create(Host, FName("TestCapsuleShape"));
	if (Capsule == nullptr)
	{
		return 3;
	}

	Capsule.SetCapsuleSize(34.0f, 88.0f, false);
	if (FMath::Abs(Capsule.GetUnscaledCapsuleRadius() - 34.0f) > 0.01f)
	{
		return 4;
	}
	if (FMath::Abs(Capsule.GetUnscaledCapsuleHalfHeight() - 88.0f) > 0.01f)
	{
		return 5;
	}

	// Half-height smaller than radius is clamped to radius by UCapsuleComponent.
	Capsule.SetCapsuleSize(50.0f, 20.0f, true);
	if (FMath::Abs(Capsule.GetUnscaledCapsuleRadius() - 50.0f) > 0.01f)
	{
		return 6;
	}
	if (Capsule.GetUnscaledCapsuleHalfHeight() < 50.0f - 0.01f)
	{
		return 7;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */
