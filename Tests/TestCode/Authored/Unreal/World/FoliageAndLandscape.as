/**
 * @summary Verify UFoliageStatistics, UFoliageType_InstancedStaticMesh, ALandscapeProxy, ALandscape, and ULandscapeComponent APIs in a headless game world.
 * @topic Unreal, World, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin foliage-statistics-and-foliage-type
 * @summary Verify UFoliageStatistics overlapping sphere and box counts and UFoliageType_InstancedStaticMesh runtime property mutations.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UStaticMesh EmptyMesh = Cast<UStaticMesh>(
		NewObject(GetTransientPackage(), UStaticMesh::StaticClass()));
	if (EmptyMesh == nullptr)
	{
		return 2;
	}

	int32 SphereCount = UFoliageStatistics::FoliageOverlappingSphereCount(
		EmptyMesh,
		FVector::ZeroVector,
		500.0f);
	if (SphereCount != 0)
	{
		return 3;
	}

	FBox QueryBox(FVector(-250.0, -250.0, -250.0), FVector(250.0, 250.0, 250.0));
	int32 BoxCount = UFoliageStatistics::FoliageOverlappingBoxCount(EmptyMesh, QueryBox);
	if (BoxCount != 0)
	{
		return 4;
	}

	UFoliageType_InstancedStaticMesh FoliageType = Cast<UFoliageType_InstancedStaticMesh>(
		NewObject(GetTransientPackage(), UFoliageType_InstancedStaticMesh::StaticClass()));
	if (FoliageType == nullptr)
	{
		return 5;
	}

	FoliageType.AlignMaxAngle = 35.0f;
	if (FMath::Abs(FoliageType.AlignMaxAngle - 35.0f) > 0.01f)
	{
		return 6;
	}

	FoliageType.RandomPitchAngle = 15.0f;
	if (FMath::Abs(FoliageType.RandomPitchAngle - 15.0f) > 0.01f)
	{
		return 7;
	}

	FoliageType.MinimumLayerWeight = 0.5f;
	if (FMath::Abs(FoliageType.MinimumLayerWeight - 0.5f) > 0.01f)
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin landscape-proxy-and-component-controls
 * @summary Verify ALandscape actor identity, material parameters, grass toggling, target layer names, and ULandscapeComponent LOD controls with cleanup.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ALandscape Landscape = Cast<ALandscape>(
		SpawnActor(ALandscape::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Landscape == nullptr)
	{
		return 2;
	}

	ALandscape SelfActor = Landscape.GetLandscapeActor();
	if (SelfActor != Landscape)
	{
		Landscape.DestroyActor();
		return 3;
	}

	Landscape.SetLandscapeMaterialScalarParameterValue(FName("RoughnessScale"), 0.75f);
	Landscape.SetLandscapeMaterialVectorParameterValue(FName("TintColor"), FLinearColor(0.2f, 0.6f, 0.3f, 1.0f));

	Landscape.SetGrassEnabled(false, false);
	if (Landscape.GetGrassEnabled())
	{
		Landscape.DestroyActor();
		return 4;
	}

	Landscape.SetGrassEnabled(true, false);
	if (!Landscape.GetGrassEnabled())
	{
		Landscape.DestroyActor();
		return 5;
	}

	TArray<FName> LayerNames = Landscape.GetTargetLayerNames(false);
	if (LayerNames.Num() != 0)
	{
		Landscape.DestroyActor();
		return 6;
	}

	ULandscapeComponent LandComp = Cast<ULandscapeComponent>(
		NewObject(Landscape, ULandscapeComponent::StaticClass()));
	if (LandComp == nullptr)
	{
		Landscape.DestroyActor();
		return 7;
	}

	TArray<ULandscapeGrassType> GrassTypes = LandComp.GetGrassTypesBP();
	if (GrassTypes.Num() != 0)
	{
		Landscape.DestroyActor();
		return 8;
	}

	LandComp.SetForcedLOD(0);
	LandComp.SetLODBias(1);
	LandComp.SetLODBias(0);

	Landscape.DestroyActor();
	return 0;
}
/** @end */
