/**
 * @summary Covers UGeometryCollectionComponent, UGeometryCollectionBlueprintLibrary, and UChaosDestructionListener APIs.
 * @topic Unreal, Physics, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin geometry-collection-damping-strain-and-bounds
 * @summary Verifies per-transform damping, local bounds, external and internal strain, crumbling, and anchoring calls.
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

	UGeometryCollectionComponent GeoComp = UGeometryCollectionComponent::Create(Host, FName("FractureComp"));
	if (GeoComp == nullptr)
	{
		return 3;
	}

	TArray<int32> Indices;
	Indices.Add(0);
	GeoComp.SetLinearDampingPerTransform(Indices, 0.45f);
	GeoComp.SetAngularDampingPerTransform(Indices, 0.35f);

	FBox LocalBounds = GeoComp.GetLocalBounds();
	if (LocalBounds.Min.ContainsNaN() || LocalBounds.Max.ContainsNaN())
	{
		return 4;
	}

	GeoComp.ApplyExternalStrain(0, FVector(0.0, 0.0, 200.0), 100.0f, 1, 0.8f, 500.0f);
	GeoComp.ApplyInternalStrain(0, FVector(0.0, 0.0, 200.0), 100.0f, 1, 0.5f, 250.0f);
	GeoComp.CrumbleCluster(0);
	GeoComp.SetAnchoredByIndex(0, true);
	GeoComp.SetAnchoredByIndex(0, false);

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin geometry-collection-blueprint-library-custom-data
 * @summary Verifies custom instance data and custom depth stencil helpers in UGeometryCollectionBlueprintLibrary.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(100.0, 0.0, 200.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UGeometryCollectionComponent GeoComp = UGeometryCollectionComponent::Create(Host, FName("CustomDataGeoComp"));
	if (GeoComp == nullptr)
	{
		return 3;
	}

	UGeometryCollectionBlueprintLibrary::SetCustomInstanceDataByIndex(GeoComp, 0, 1.5f);
	UGeometryCollectionBlueprintLibrary::SetCustomInstanceDataByName(GeoComp, FName("DamageFactor"), 0.75f);
	UGeometryCollectionBlueprintLibrary::SetCustomDepthStencil(GeoComp, true, 7);
	UGeometryCollectionBlueprintLibrary::SetCustomDepthStencil(GeoComp, false, 0);

	GeoComp.SetRenderCustomDepth(true);
	GeoComp.SetCustomDepthStencilValue(7);

	GeoComp.SetRenderCustomDepth(false);
	GeoComp.SetCustomDepthStencilValue(0);

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin chaos-destruction-listener-registration-and-settings
 * @summary Verifies solver and geometry collection registration plus collision and breaking event request settings.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor ListenerHost = SpawnActor(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AChaosSolverActor SolverActor = Cast<AChaosSolverActor>(
		SpawnActor(AChaosSolverActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	AGeometryCollectionActor GeoActor = Cast<AGeometryCollectionActor>(
		SpawnActor(AGeometryCollectionActor::StaticClass(), FVector(50.0, 0.0, 100.0), FRotator::ZeroRotator));
	if (ListenerHost == nullptr || SolverActor == nullptr || GeoActor == nullptr)
	{
		return 2;
	}

	UChaosDestructionListener Listener = UChaosDestructionListener::Create(ListenerHost, FName("DestructionListener"));
	if (Listener == nullptr)
	{
		return 3;
	}

	Listener.AddChaosSolverActor(SolverActor);
	Listener.AddGeometryCollectionActor(GeoActor);

	FChaosCollisionEventRequestSettings CollisionSettings;
	CollisionSettings.MaxNumberResults = 16;
	CollisionSettings.MinMass = 1.0f;
	CollisionSettings.MinSpeed = 10.0f;
	Listener.SetCollisionEventRequestSettings(CollisionSettings);

	FChaosBreakingEventRequestSettings BreakingSettings;
	BreakingSettings.MaxNumberOfResults = 12;
	BreakingSettings.MinRadius = 5.0f;
	BreakingSettings.MinSpeed = 2.0f;
	Listener.SetBreakingEventRequestSettings(BreakingSettings);

	Listener.SetCollisionEventEnabled(true);
	Listener.SetBreakingEventEnabled(true);
	if (!Listener.IsEventListening())
	{
		return 4;
	}

	Listener.SetCollisionEventEnabled(false);
	Listener.SetBreakingEventEnabled(false);
	if (Listener.IsEventListening())
	{
		return 5;
	}

	Listener.RemoveChaosSolverActor(SolverActor);
	Listener.RemoveGeometryCollectionActor(GeoActor);

	ListenerHost.DestroyActor();
	SolverActor.DestroyActor();
	GeoActor.DestroyActor();
	return 0;
}
/** @end */
