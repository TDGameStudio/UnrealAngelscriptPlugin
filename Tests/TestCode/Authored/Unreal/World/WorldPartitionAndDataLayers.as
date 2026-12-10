/**
 * @summary Verify UDataLayerManager, UDataLayerAsset, UDataLayerInstance, UWorldPartitionSubsystem, UWorldPartitionBlueprintLibrary, and ALocationVolume APIs.
 * @topic Unreal, World, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin data-layer-asset-and-instance-queries
 * @summary Verify UDataLayerAsset type, runtime flag, debug color, and UDataLayerInstance visibility and runtime state accessors.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UDataLayerAsset Asset = Cast<UDataLayerAsset>(
		NewObject(GetTransientPackage(), UDataLayerAsset::StaticClass()));
	if (Asset == nullptr)
	{
		return 2;
	}

	EDataLayerType AssetType = Asset.GetType();
	bool bIsRuntime = Asset.IsRuntime();
	if (bIsRuntime && AssetType != EDataLayerType::Runtime)
	{
		return 3;
	}

	FColor DebugColor = Asset.GetDebugColor();
	if (DebugColor.A == 0 && DebugColor.R == 0 && DebugColor.G == 0 && DebugColor.B == 0)
	{
		return 4;
	}

	UDataLayerInstance Instance = Cast<UDataLayerInstance>(
		NewObject(GetTransientPackage(), UDataLayerInstance::StaticClass()));
	if (Instance == nullptr)
	{
		return 5;
	}

	bool bInitialVis = Instance.IsInitiallyVisible();
	bool bCurrentVis = Instance.IsVisible();
	bool bEffectiveVis = Instance.IsEffectiveVisible();
	if (bEffectiveVis && !bCurrentVis)
	{
		return 6;
	}
	if (bCurrentVis != bInitialVis)
	{
		return 7;
	}

	if (Instance.GetInitialRuntimeState() != EDataLayerRuntimeState::Unloaded)
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin data-layer-manager-null-safe-queries
 * @summary Verify UDataLayerManager lookup and runtime state operations on a headless non-World-Partition world.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UDataLayerManager Manager = UWorldPartitionBlueprintLibrary::GetDataLayerManager();
	if (Manager == nullptr)
	{
		Manager = UWorldPartitionBlueprintLibrary::GetDataLayerManagerForObject(World);
	}

	UDataLayerAsset ProbeAsset = Cast<UDataLayerAsset>(
		NewObject(GetTransientPackage(), UDataLayerAsset::StaticClass()));
	if (ProbeAsset == nullptr)
	{
		return 2;
	}

	if (Manager != nullptr)
	{
		TArray<UDataLayerInstance> Instances = Manager.GetDataLayerInstances();
		if (Instances.Contains(nullptr))
		{
			return 3;
		}

		const UDataLayerInstance FromAsset = Manager.GetDataLayerInstanceFromAsset(ProbeAsset);
		if (FromAsset != nullptr)
		{
			return 4;
		}

		const UDataLayerInstance FromName = Manager.GetDataLayerInstanceFromName(FName("NonExistentLayer"));
		if (FromName != nullptr)
		{
			return 5;
		}

		EDataLayerRuntimeState NullState = Manager.GetDataLayerInstanceRuntimeState(nullptr);
		if (NullState != EDataLayerRuntimeState::Unloaded)
		{
			return 6;
		}

		bool bSetNull = Manager.SetDataLayerInstanceRuntimeState(nullptr, EDataLayerRuntimeState::Loaded, false);
		if (bSetNull)
		{
			return 7;
		}
	}

	return 0;
}
/** @end */

/**
 * @begin world-partition-subsystem-bounds-and-location-volume
 * @summary Verify UWorldPartitionSubsystem streaming completion, UWorldPartitionBlueprintLibrary runtime bounds, and ALocationVolume load state.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UWorldPartitionSubsystem WPSubsystem = Cast<UWorldPartitionSubsystem>(
		USubsystemLibrary::GetWorldSubsystem(UWorldPartitionSubsystem::StaticClass()));
	if (WPSubsystem != nullptr)
	{
		TArray<FWorldPartitionStreamingQuerySource> EmptySources;
		bool bCompleted = WPSubsystem.IsStreamingCompleted(
			EWorldPartitionRuntimeCellState::Activated,
			EmptySources,
			false);
		if (!bCompleted)
		{
			return 2;
		}
	}

	FBox RuntimeBounds = UWorldPartitionBlueprintLibrary::GetRuntimeWorldBounds();
	if (RuntimeBounds.Min.ContainsNaN() || RuntimeBounds.Max.ContainsNaN())
	{
		return 3;
	}

	ALocationVolume LocVolume = Cast<ALocationVolume>(
		SpawnActor(ALocationVolume::StaticClass(), FVector(100.0, 100.0, 0.0), FRotator::ZeroRotator));
	if (LocVolume == nullptr)
	{
		return 4;
	}

	bool bInitialLoaded = LocVolume.IsLoaded();
	LocVolume.Load();
	LocVolume.Unload();
	if (LocVolume.IsLoaded() != bInitialLoaded)
	{
		LocVolume.DestroyActor();
		return 5;
	}

	LocVolume.DestroyActor();
	return 0;
}
/** @end */
