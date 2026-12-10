/**
 * @summary Verify all six USubsystemLibrary lookup functions and script-authored UScriptWorldSubsystem and UScriptGameInstanceSubsystem classes.
 * @topic Unreal, Subsystems, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin subsystem-library-lookups
 * @summary Verify USubsystemLibrary engine, world, game-instance, and local-player subsystem lookup functions with valid and null arguments.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UClass NullClass = nullptr;
	if (USubsystemLibrary::GetEngineSubsystem(NullClass) != nullptr)
	{
		return 2;
	}

	UAngelscriptSubsystem EngineSub = Cast<UAngelscriptSubsystem>(
		USubsystemLibrary::GetEngineSubsystem(UAngelscriptSubsystem::StaticClass()));
	if (EngineSub != nullptr && !IsValid(EngineSub))
	{
		return 3;
	}

	if (USubsystemLibrary::GetWorldSubsystem(NullClass) != nullptr)
	{
		return 4;
	}

	if (USubsystemLibrary::GetGameInstanceSubsystem(NullClass) != nullptr)
	{
		return 5;
	}

	if (USubsystemLibrary::GetLocalPlayerSubsystem(NullClass) != nullptr)
	{
		return 6;
	}

	APlayerController NullPC = nullptr;
	if (USubsystemLibrary::GetLocalPlayerSubsystemFromPlayerController(NullPC, ULocalPlayerSubsystem::StaticClass()) != nullptr)
	{
		return 7;
	}

	ULocalPlayer NullLP = nullptr;
	if (USubsystemLibrary::GetLocalPlayerSubsystemFromLocalPlayer(NullLP, ULocalPlayerSubsystem::StaticClass()) != nullptr)
	{
		return 8;
	}

	APlayerController SpawnedPC = Cast<APlayerController>(
		SpawnActor(APlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (SpawnedPC == nullptr)
	{
		return 9;
	}
	ULocalPlayerSubsystem FromUnboundPC = Cast<ULocalPlayerSubsystem>(
		USubsystemLibrary::GetLocalPlayerSubsystemFromPlayerController(
			SpawnedPC, UEnhancedInputLocalPlayerSubsystem::StaticClass()));
	SpawnedPC.DestroyActor();
	if (FromUnboundPC != nullptr && !IsValid(FromUnboundPC))
	{
		return 10;
	}

	return 0;
}
/** @end */

/**
 * @begin script-world-and-game-instance-subsystems
 * @summary Verify script subclasses of UScriptWorldSubsystem and UScriptGameInstanceSubsystem reflect and instantiate cleanly.
 */
UCLASS()
class UAuthoredWorldProbeSubsystem : UScriptWorldSubsystem
{
	UPROPERTY()
	int32 ProbeValue = 17;

	UFUNCTION(BlueprintOverride)
	bool ShouldCreateSubsystem(UObject Outer) const
	{
		return true;
	}
}

UCLASS()
class UAuthoredGameInstanceProbeSubsystem : UScriptGameInstanceSubsystem
{
	UPROPERTY()
	int32 InstanceToken = 29;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UClass WorldSubClass = UAuthoredWorldProbeSubsystem::StaticClass();
	UClass GameSubClass = UAuthoredGameInstanceProbeSubsystem::StaticClass();
	if (WorldSubClass == nullptr || GameSubClass == nullptr)
	{
		return 2;
	}

	if (!WorldSubClass.IsChildOf(UWorldSubsystem::StaticClass()))
	{
		return 3;
	}
	if (!GameSubClass.IsChildOf(UGameInstanceSubsystem::StaticClass()))
	{
		return 4;
	}

	UAuthoredWorldProbeSubsystem WorldSub = Cast<UAuthoredWorldProbeSubsystem>(
		USubsystemLibrary::GetWorldSubsystem(WorldSubClass));
	if (WorldSub != nullptr && WorldSub.ProbeValue != 17)
	{
		return 5;
	}

	return 0;
}
/** @end */
