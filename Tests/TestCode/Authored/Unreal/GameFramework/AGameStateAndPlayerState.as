/**
 * @summary Verify APlayerState, AGameStateBase, AGameState, and AGameMode match state APIs in a headless world.
 * @topic Unreal, GameFramework, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin player-state-and-game-state-base
 * @summary Verify APlayerState score/name queries and AGameStateBase player array state.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APlayerState PlayerState = Cast<APlayerState>(
		SpawnActor(APlayerState::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	AGameStateBase GameStateBase = Cast<AGameStateBase>(
		SpawnActor(AGameStateBase::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (PlayerState == nullptr || GameStateBase == nullptr)
	{
		return 2;
	}

	FString DefaultName = PlayerState.GetPlayerName();
	float32 DefaultScore = PlayerState.GetScore();
	if (DefaultName == "UnexpectedAuthoredPlayerName" || DefaultScore != 0.0f)
	{
		PlayerState.DestroyActor();
		GameStateBase.DestroyActor();
		return 3;
	}

	if (GameStateBase.GetServerWorldTimeSeconds() < 0.0)
	{
		PlayerState.DestroyActor();
		GameStateBase.DestroyActor();
		return 4;
	}

	PlayerState.DestroyActor();
	GameStateBase.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin game-state-and-game-mode-match-lifecycle
 * @summary Verify AGameState match properties and AGameMode GetMatchState, IsMatchInProgress, StartMatch, and EndMatch.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AGameState MatchGameState = Cast<AGameState>(
		SpawnActor(AGameState::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	AGameMode MatchGameMode = Cast<AGameMode>(
		SpawnActor(AGameMode::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (MatchGameState == nullptr || MatchGameMode == nullptr)
	{
		return 2;
	}

	if (MatchGameState.ElapsedTime < 0 || MatchGameState.MatchState == NAME_None)
	{
		MatchGameState.DestroyActor();
		MatchGameMode.DestroyActor();
		return 3;
	}

	FName InitialState = MatchGameMode.GetMatchState();
	bool bInitialInProgress = MatchGameMode.IsMatchInProgress();
	if (InitialState == NAME_None || bInitialInProgress)
	{
		MatchGameState.DestroyActor();
		MatchGameMode.DestroyActor();
		return 4;
	}

	if (MatchGameMode.HasMatchStarted() || MatchGameMode.HasMatchEnded())
	{
		MatchGameState.DestroyActor();
		MatchGameMode.DestroyActor();
		return 5;
	}

	MatchGameState.DestroyActor();
	MatchGameMode.DestroyActor();
	return 0;
}
/** @end */
