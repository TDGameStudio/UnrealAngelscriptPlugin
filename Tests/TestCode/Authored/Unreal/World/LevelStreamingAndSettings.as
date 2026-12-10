/**
 * @summary Verify ULevelStreaming, ULevelStreamingDynamic, ALevelStreamingVolume, AWorldSettings, and UWorld GetStreamingLevels APIs.
 * @topic Unreal, World, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin level-streaming-state-and-transform
 * @summary Verify ULevelStreaming unload request flags, package name, loaded and visibility queries, pending state, and transform mutation.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ULevelStreamingDynamic Streaming = Cast<ULevelStreamingDynamic>(
		NewObject(World, ULevelStreamingDynamic::StaticClass()));
	if (Streaming == nullptr)
	{
		return 2;
	}

	if (Streaming.GetIsRequestingUnloadAndRemoval())
	{
		return 3;
	}

	Streaming.SetIsRequestingUnloadAndRemoval(true);
	if (!Streaming.GetIsRequestingUnloadAndRemoval())
	{
		return 4;
	}

	Streaming.SetIsRequestingUnloadAndRemoval(false);
	if (Streaming.GetIsRequestingUnloadAndRemoval())
	{
		return 5;
	}

	if (Streaming.GetWorldAssetPackageFName() != NAME_None)
	{
		return 6;
	}
	if (Streaming.IsLevelVisible())
	{
		return 7;
	}
	if (Streaming.IsLevelLoaded())
	{
		return 8;
	}
	if (Streaming.IsStreamingStatePending())
	{
		return 9;
	}

	FTransform DesiredTransform(FRotator(0.0, 90.0, 0.0), FVector(250.0, 500.0, 0.0), FVector(1.0, 1.0, 1.0));
	Streaming.LevelTransform = DesiredTransform;
	if (!Streaming.LevelTransform.GetLocation().Equals(FVector(250.0, 500.0, 0.0), 0.01))
	{
		return 10;
	}

	bool bLoadSucceeded = true;
	ULevelStreamingDynamic MissingInstance = ULevelStreamingDynamic::LoadLevelInstance(
		"/Game/NonExistentLevelForHeadlessTest",
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		bLoadSucceeded,
		"",
		ULevelStreamingDynamic::StaticClass(),
		false);
	if (bLoadSucceeded && MissingInstance == nullptr)
	{
		return 11;
	}

	return 0;
}
/** @end */

/**
 * @begin level-streaming-volume-and-world-settings
 * @summary Verify ALevelStreamingVolume properties, AWorldSettings flags, and UWorld GetStreamingLevels access.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
	if (StreamingLevels.Num() != 0)
	{
		return 2;
	}

	AWorldSettings Settings = Cast<AWorldSettings>(
		UGameplayStatics::GetActorOfClass(AWorldSettings::StaticClass()));
	if (Settings == nullptr)
	{
		return 3;
	}

	if (Settings.GetbEnableWorldComposition())
	{
		return 4;
	}
	if (Settings.GetbGlobalGravitySet())
	{
		return 5;
	}
	if (Settings.GetbEnableWorldBoundsChecks() && Settings.KillZ >= 0.0f)
	{
		return 6;
	}

	ALevelStreamingVolume Volume = Cast<ALevelStreamingVolume>(
		SpawnActor(ALevelStreamingVolume::StaticClass(), FVector(0.0, 0.0, 0.0), FRotator::ZeroRotator));
	if (Volume == nullptr)
	{
		return 7;
	}

	Volume.SetbDisabled(true);
	if (!Volume.GetbDisabled())
	{
		Volume.DestroyActor();
		return 8;
	}

	Volume.SetbEditorPreVisOnly(true);
	if (!Volume.GetbEditorPreVisOnly())
	{
		Volume.DestroyActor();
		return 9;
	}

	Volume.StreamingUsage = EStreamingVolumeUsage::SVB_Loading;
	if (Volume.StreamingUsage != EStreamingVolumeUsage::SVB_Loading)
	{
		Volume.DestroyActor();
		return 10;
	}

	Volume.DestroyActor();
	return 0;
}
/** @end */
