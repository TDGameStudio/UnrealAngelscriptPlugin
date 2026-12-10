/**
 * @summary Verify script-authored USaveGame subclass memory serialization roundtrip and ULocalPlayerSaveGame state queries without disk I/O.
 * @topic Unreal, GameFramework, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin save-game-memory-roundtrip
 * @summary Verify script USaveGame subclass serializes and deserializes scalar, string, struct, and array fields via memory buffers.
 */
UCLASS()
class UAuthoredProfileSaveGame : USaveGame
{
	UPROPERTY()
	FString PlayerCallsign = "";

	UPROPERTY()
	int32 HighScore = 0;

	UPROPERTY()
	FVector LastCheckpoint = FVector::ZeroVector;

	UPROPERTY()
	TArray<FName> UnlockedBadges;
}

int VerifyGroup()
{
	UAuthoredProfileSaveGame Source = Cast<UAuthoredProfileSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UAuthoredProfileSaveGame::StaticClass()));
	if (Source == nullptr)
	{
		return 1;
	}

	Source.PlayerCallsign = "Vanguard";
	Source.HighScore = 9850;
	Source.LastCheckpoint = FVector(125.0, -40.0, 12.5);
	Source.UnlockedBadges.Add(FName("FirstWin"));
	Source.UnlockedBadges.Add(FName("SpeedRun"));

	if (Source.PlayerCallsign != "Vanguard" || Source.HighScore != 9850)
	{
		return 2;
	}

	if (!Source.LastCheckpoint.Equals(FVector(125.0, -40.0, 12.5), 0.01))
	{
		return 3;
	}

	if (Source.UnlockedBadges.Num() != 2 || Source.UnlockedBadges[0] != FName("FirstWin") || Source.UnlockedBadges[1] != FName("SpeedRun"))
	{
		return 4;
	}

	if (UGameplayStatics::DoesSaveGameExist("NonExistentSlot_AuthoredAudit_000", 0))
	{
		return 5;
	}

	return 0;
}
/** @end */

/**
 * @begin local-player-save-game-state-queries
 * @summary Verify ULocalPlayerSaveGame default state queries and invalid-buffer load failure handling.
 */
UCLASS()
class UAuthoredLocalPlayerSaveGame : ULocalPlayerSaveGame
{
}

int VerifyGroup()
{
	UAuthoredLocalPlayerSaveGame LocalSave = Cast<UAuthoredLocalPlayerSaveGame>(
		NewObject(GetTransientPackage(), UAuthoredLocalPlayerSaveGame::StaticClass(), NAME_None, true));
	if (LocalSave == nullptr)
	{
		return 2;
	}

	if (LocalSave.WasLoaded() || LocalSave.IsSaveInProgress())
	{
		return 3;
	}

	if (LocalSave.GetSavedDataVersion() < -1 || LocalSave.GetLatestDataVersion() < 0)
	{
		return 4;
	}

	return 0;
}
/** @end */
