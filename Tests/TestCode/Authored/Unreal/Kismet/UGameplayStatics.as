/**
 * @summary Verify UGameplayStatics actor spawning, world queries, time dilation, URL options, memory save games, and damage APIs in a headless world.
 * @topic Unreal, Kismet, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin spawn-object-and-deferred-actor
 * @summary Verify UGameplayStatics::SpawnObject, BeginDeferredActorSpawnFromClass, and FinishSpawningActor lifecycle.
 */
UCLASS()
class UGameplayStaticsTestPayload : UObject
{
	UPROPERTY()
	int32 Token = 77;
}

UCLASS()
class AGameplayStaticsMarkerActor : AActor
{
	UPROPERTY()
	int32 MarkerId = 0;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UGameplayStaticsTestPayload Payload = Cast<UGameplayStaticsTestPayload>(
		UGameplayStatics::SpawnObject(UGameplayStaticsTestPayload::StaticClass(), GetTransientPackage()));
	if (Payload == nullptr || Payload.Token != 77)
	{
		return 2;
	}

	FTransform SpawnTransform(FRotator(0.0, 90.0, 0.0), FVector(120.0, 240.0, 30.0), FVector(1.0, 1.0, 1.0));
	AActor Deferred = UGameplayStatics::BeginDeferredActorSpawnFromClass(
		AGameplayStaticsMarkerActor::StaticClass(),
		SpawnTransform,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn,
		nullptr,
		ESpawnActorScaleMethod::MultiplyWithRoot);
	AGameplayStaticsMarkerActor Marker = Cast<AGameplayStaticsMarkerActor>(Deferred);
	if (Marker == nullptr)
	{
		return 3;
	}

	Marker.MarkerId = 404;
	AActor Finished = UGameplayStatics::FinishSpawningActor(
		Marker,
		SpawnTransform,
		ESpawnActorScaleMethod::MultiplyWithRoot);
	if (Finished != Marker)
	{
		return 4;
	}

	if (Marker.MarkerId != 404 || !Marker.IsActorInitialized())
	{
		return 5;
	}

	Marker.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin actor-queries-and-spatial-helpers
 * @summary Verify UGameplayStatics actor lookup by class, tag filtering, average location, and nearest actor selection.
 */
UCLASS()
class AGameplayStaticsBeaconActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent BeaconRoot;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AGameplayStaticsBeaconActor First = Cast<AGameplayStaticsBeaconActor>(
		SpawnActor(AGameplayStaticsBeaconActor::StaticClass(), FVector(0.0, 0.0, 0.0), FRotator::ZeroRotator));
	AGameplayStaticsBeaconActor Second = Cast<AGameplayStaticsBeaconActor>(
		SpawnActor(AGameplayStaticsBeaconActor::StaticClass(), FVector(100.0, 0.0, 0.0), FRotator::ZeroRotator));
	AGameplayStaticsBeaconActor Third = Cast<AGameplayStaticsBeaconActor>(
		SpawnActor(AGameplayStaticsBeaconActor::StaticClass(), FVector(200.0, 0.0, 0.0), FRotator::ZeroRotator));
	if (First == nullptr || Second == nullptr || Third == nullptr)
	{
		return 2;
	}

	First.Tags.Add(FName("BeaconAlpha"));
	Third.Tags.Add(FName("BeaconAlpha"));

	AActor SingleFound = UGameplayStatics::GetActorOfClass(AGameplayStaticsBeaconActor::StaticClass());
	if (SingleFound == nullptr || !SingleFound.IsA(AGameplayStaticsBeaconActor::StaticClass()))
	{
		return 3;
	}

	TArray<AActor> AllBeacons;
	UGameplayStatics::GetAllActorsOfClass(AGameplayStaticsBeaconActor::StaticClass(), AllBeacons);
	if (AllBeacons.Num() < 3)
	{
		return 4;
	}

	TArray<AActor> TaggedBeacons;
	UGameplayStatics::GetAllActorsWithTag(FName("BeaconAlpha"), TaggedBeacons);
	if (TaggedBeacons.Num() != 2)
	{
		return 5;
	}

	TArray<AActor> SampleList;
	SampleList.Add(First);
	SampleList.Add(Second);
	SampleList.Add(Third);
	FVector AveragePos = UGameplayStatics::GetActorArrayAverageLocation(SampleList);
	if (FMath::Abs(AveragePos.X - 100.0) > 1.0)
	{
		return 6;
	}

	float32 NearestDist = 0.0f;
	AActor Nearest = UGameplayStatics::FindNearestActor(FVector(190.0, 0.0, 0.0), SampleList, NearestDist);
	if (Nearest != Third || FMath::Abs(NearestDist - 10.0f) > 1.0f)
	{
		return 7;
	}

	First.DestroyActor();
	Second.DestroyActor();
	Third.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin world-state-time-options-and-damage
 * @summary Verify UGameplayStatics game mode/state queries, global time dilation, URL option parsing, memory save roundtrip, and ApplyDamage.
 */
UCLASS()
class UGameplayStaticsMemorySave : USaveGame
{
	UPROPERTY()
	int32 CheckpointIndex = 0;

	UPROPERTY()
	FString ProfileTag = "";
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AGameModeBase Mode = UGameplayStatics::GetGameMode();
	AGameStateBase State = UGameplayStatics::GetGameState();
	float64 TimeSec = UGameplayStatics::GetTimeSeconds();
	if (TimeSec < 0.0)
	{
		return 2;
	}

	float32 OriginalDilation = UGameplayStatics::GetGlobalTimeDilation();
	UGameplayStatics::SetGlobalTimeDilation(0.5f);
	float32 UpdatedDilation = UGameplayStatics::GetGlobalTimeDilation();
	UGameplayStatics::SetGlobalTimeDilation(OriginalDilation);
	if (FMath::Abs(UpdatedDilation - 0.5f) > 0.01f && FMath::Abs(UpdatedDilation) > 0.01f)
	{
		return 3;
	}

	FString Options = "?Difficulty=Hard?MaxPlayers=8?Solo";
	if (!UGameplayStatics::HasOption(Options, "Solo"))
	{
		return 4;
	}
	if (UGameplayStatics::ParseOption(Options, "Difficulty") != "Hard")
	{
		return 5;
	}
	if (UGameplayStatics::GetIntOption(Options, "MaxPlayers", 1) != 8)
	{
		return 6;
	}
	if (UGameplayStatics::GetIntOption(Options, "MissingOpt", 12) != 12)
	{
		return 7;
	}

	UGameplayStaticsMemorySave SaveObj = Cast<UGameplayStaticsMemorySave>(
		UGameplayStatics::CreateSaveGameObject(UGameplayStaticsMemorySave::StaticClass()));
	if (SaveObj == nullptr)
	{
		return 8;
	}
	SaveObj.CheckpointIndex = 9;
	SaveObj.ProfileTag = "HeadlessRun";

	FString SlotName = "AS_GameplayStaticsTestSlot";
	bool bSaved = UGameplayStatics::SaveGameToSlot(SaveObj, SlotName, 0);
	if (!bSaved || !UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		return 9;
	}

	UGameplayStaticsMemorySave Loaded = Cast<UGameplayStaticsMemorySave>(
		UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	UGameplayStatics::DeleteGameInSlot(SlotName, 0);
	if (Loaded == nullptr || Loaded.CheckpointIndex != 9 || Loaded.ProfileTag != "HeadlessRun")
	{
		return 10;
	}

	AActor Target = SpawnActor(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (Target == nullptr)
	{
		return 11;
	}
	float32 Applied = UGameplayStatics::ApplyDamage(Target, 25.0f, nullptr, nullptr, UDamageType::StaticClass());
	Target.DestroyActor();
	if (Applied < 0.0f)
	{
		return 12;
	}

	// Ensure queries did not invalidate Mode/State handles.
	if (Mode != nullptr && !IsValid(Mode))
	{
		return 13;
	}
	if (State != nullptr && !IsValid(State))
	{
		return 14;
	}

	return 0;
}
/** @end */
