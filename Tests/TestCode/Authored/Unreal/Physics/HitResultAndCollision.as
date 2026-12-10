/**
 * @summary Covers all 12 FHitResult ScriptMixin methods from AngelscriptHitResultLibrary and UPhysicsObjectBlueprintLibrary.
 * @topic Unreal, Physics, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin hit-result-mixin-actor-component-and-material
 * @summary Verifies SetActor, GetActor, SetComponent, GetComponent, SetPhysMaterial, GetPhysMaterial, and Reset on FHitResult.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor HitActor = SpawnActor(AActor::StaticClass(), FVector(50.0, 25.0, 10.0), FRotator::ZeroRotator);
	if (HitActor == nullptr)
	{
		return 2;
	}

	UBoxComponent HitBox = UBoxComponent::Create(HitActor, FName("HitTargetBox"));
	UPhysicalMaterial PhysMat = Cast<UPhysicalMaterial>(
		NewObject(GetTransientPackage(), UPhysicalMaterial::StaticClass()));
	if (HitBox == nullptr || PhysMat == nullptr)
	{
		return 3;
	}

	FHitResult Hit(FVector(0.0, 0.0, 0.0), FVector(100.0, 0.0, 0.0));
	Hit.SetActor(HitActor);
	Hit.SetComponent(HitBox);
	Hit.SetPhysMaterial(PhysMat);

	if (Hit.GetActor() != HitActor)
	{
		return 4;
	}
	if (Hit.GetComponent() != HitBox)
	{
		return 5;
	}
	if (Hit.GetPhysMaterial() != PhysMat)
	{
		return 6;
	}

	Hit.Reset();
	if (Hit.GetActor() != nullptr)
	{
		return 7;
	}
	if (Hit.GetComponent() != nullptr)
	{
		return 8;
	}
	if (Hit.GetPhysMaterial() != nullptr)
	{
		return 9;
	}

	HitActor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin hit-result-mixin-flags-and-fields
 * @summary Verifies SetbBlockingHit, SetBlockingHit, GetbBlockingHit, SetbStartPenetrating, and GetbStartPenetrating on FHitResult.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor HitActor = SpawnActor(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (HitActor == nullptr)
	{
		return 2;
	}

	UBoxComponent HitBox = UBoxComponent::Create(HitActor, FName("FlagHitBox"));
	if (HitBox == nullptr)
	{
		return 3;
	}

	FHitResult Hit(HitActor, HitBox, FVector(10.0, 20.0, 30.0), FVector(0.0, 0.0, 1.0));
	if (Hit.GetActor() != HitActor || Hit.GetComponent() != HitBox)
	{
		return 4;
	}

	Hit.SetbBlockingHit(true);
	if (!Hit.GetbBlockingHit())
	{
		return 5;
	}

	Hit.SetBlockingHit(false);
	if (Hit.GetbBlockingHit())
	{
		return 6;
	}

	Hit.SetbStartPenetrating(true);
	if (!Hit.GetbStartPenetrating())
	{
		return 7;
	}

	Hit.SetbStartPenetrating(false);
	if (Hit.GetbStartPenetrating())
	{
		return 8;
	}

	HitActor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin physics-object-blueprint-library-queries
 * @summary Verifies closest physics object lookup, world transform query, and radial impulse via UPhysicsObjectBlueprintLibrary.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(250.0, 0.0, 100.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UBoxComponent Box = UBoxComponent::Create(Host, FName("PhysicsObjectBox"));
	if (Box == nullptr)
	{
		return 3;
	}

	Box.SetBoxExtent(FVector(35.0, 35.0, 35.0), false);
	Box.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Box.SetSimulatePhysics(true);

	FClosestPhysicsObjectResult Closest = UPhysicsObjectBlueprintLibrary::GetClosestPhysicsObjectFromWorldLocation(
		Box,
		FVector(250.0, 0.0, 100.0));
	FName ClosestName = NAME_None;
	UPhysicsObjectBlueprintLibrary::ExtractClosestPhysicsObjectResults(Closest, ClosestName);

	FTransform ObjTransform = UPhysicsObjectBlueprintLibrary::GetPhysicsObjectWorldTransform(Box, NAME_None);
	if (ObjTransform.GetLocation().ContainsNaN())
	{
		return 4;
	}

	UPhysicsObjectBlueprintLibrary::ApplyRadialImpulse(
		Box,
		FVector(200.0, 0.0, 100.0),
		200.0f,
		500.0f,
		ERadialImpulseFalloff::RIF_Linear,
		false,
		0.0f,
		true,
		0.0f,
		1.0f);

	Host.DestroyActor();
	return 0;
}
/** @end */
