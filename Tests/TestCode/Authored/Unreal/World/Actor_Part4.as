/**
 * @summary Actor fixture suite part 4 split from Actor.as.
 * @topic Unreal, World, GameTest
 */

/**
 * @begin get-unpaused-time-seconds
 * @summary Clock values are copies.
 * @topic Deferred
 */
// AS-facing API:

bool ObserveGetUnpausedTimeSecondsNominal(UWorld World, float64 ExpectedMinimum)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_01 setup: required World is null");
	}
	return World.GetUnpausedTimeSeconds() >= ExpectedMinimum;
}
/** @end */

/**
 * @begin get-real-time-seconds
 * @summary Clock values are copies.
 * @topic Deferred
 */
// AS-facing API:

bool ObserveGetRealTimeSecondsNominal(UWorld World, float64 ExpectedMinimum)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_01 setup: required World is null");
	}
	return World.GetRealTimeSeconds() >= ExpectedMinimum;
}
/** @end */

/**
 * @begin get-audio-time-seconds
 * @summary Clock values are copies.
 * @topic Deferred
 */
// AS-facing API:

bool ObserveGetAudioTimeSecondsNominal(UWorld World, float64 ExpectedMinimum)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_01 setup: required World is null");
	}
	return World.GetAudioTimeSeconds() >= ExpectedMinimum;
}
/** @end */

/**
 * @begin get-delta-seconds
 * @summary Observe Actor get delta seconds behavior.
 * @topic Deferred
 */
// expected game-instance presence, and a follow-
// up Num() read on the returned
// actor array reference.
// Expected observations: returned bool is the exact comparison. GetActors
// Num is stable across two aliasing reads.
// Boundary/ownership: GetActors aliases level storage; entries may be null.
// GetGameInstance does not transfer ownership. SetupOwner=Runner.
bool ObserveGetDeltaSecondsNominal(UWorld World, float32 ExpectedMinimum)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required World is null");
	}
	return World.GetDeltaSeconds() >= ExpectedMinimum;
}
/** @end */

/**
 * @begin is-starting-up
 * @summary GetGameInstance does not transfer ownership.
 * @topic Deferred
 */
// expected game-instance presence, and a follow-

bool ObserveIsStartingUpNominal(UWorld World, bool bExpectStartingUp)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required World is null");
	}
	return World.IsStartingUp() == bExpectStartingUp;
}
/** @end */

/**
 * @begin is-tearing-down
 * @summary GetGameInstance does not transfer ownership.
 * @topic Deferred
 */
// expected game-instance presence, and a follow-

bool ObserveIsTearingDownNominal(UWorld World, bool bExpectTearingDown)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required World is null");
	}
	return World.IsTearingDown() == bExpectTearingDown;
}
/** @end */

/**
 * @begin get-game-instance-host
 * @summary GetGameInstance does not transfer ownership.
 * @topic Deferred
 */
// expected game-instance presence, and a follow-

bool ObserveGetGameInstanceNominal(UWorld World, bool bExpectInstance)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required World is null");
	}
	UGameInstance GameInstance = World.GetGameInstance();
	if (bExpectInstance)
	{
		return GameInstance != nullptr;
	}
	return GameInstance == nullptr;
}
/** @end */

/**
 * @begin get-level-script-actor
 * @summary GetGameInstance does not transfer ownership.
 * @topic Deferred
 */
// expected game-instance presence, and a follow-

bool ObserveGetLevelScriptActorNominal(UWorld World, bool bExpectWorldScript, bool bExpectLevelScript)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required World is null");
	}
	ULevel PersistentLevel = World.GetPersistentLevel();
	if (PersistentLevel == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required PersistentLevel is null");
	}
	ALevelScriptActor WorldLevelScript = World.GetLevelScriptActor();
	ALevelScriptActor LevelScript = PersistentLevel.GetLevelScriptActor();
	if (bExpectWorldScript)
	{
		if (WorldLevelScript == nullptr)
		{
			return false;
		}
	}
	else if (WorldLevelScript != nullptr)
	{
		return false;
	}
	if (bExpectLevelScript)
	{
		return LevelScript != nullptr;
	}
	return LevelScript == nullptr;
}
/** @end */

/**
 * @begin get-persistent-level
 * @summary GetGameInstance does not transfer ownership.
 * @topic Deferred
 */
// expected game-instance presence, and a follow-

bool ObserveGetPersistentLevelNominal(UWorld World)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required World is null");
	}
	ULevel PersistentLevel = World.GetPersistentLevel();
	return PersistentLevel != nullptr;
}
/** @end */

/**
 * @begin is-visible
 * @summary GetGameInstance does not transfer ownership.
 * @topic Deferred
 */
// expected game-instance presence, and a follow-

bool ObserveIsVisibleNominal(UWorld World, bool bExpectVisible)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required World is null");
	}
	ULevel PersistentLevel = World.GetPersistentLevel();
	if (PersistentLevel == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required PersistentLevel is null");
	}
	return PersistentLevel.IsVisible() == bExpectVisible;
}
/** @end */

/**
 * @begin is-being-removed
 * @summary GetGameInstance does not transfer ownership.
 * @topic Deferred
 */
// expected game-instance presence, and a follow-

bool ObserveIsBeingRemovedNominal(UWorld World, bool bExpectBeingRemoved)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required World is null");
	}
	ULevel PersistentLevel = World.GetPersistentLevel();
	if (PersistentLevel == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required PersistentLevel is null");
	}
	return PersistentLevel.IsBeingRemoved() == bExpectBeingRemoved;
}
/** @end */

/**
 * @begin get-actors
 * @summary GetGameInstance does not transfer ownership.
 * @topic Deferred
 */
// expected game-instance presence, and a follow-

bool ObserveGetActorsNominal(UWorld World)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required World is null");
	}
	ULevel PersistentLevel = World.GetPersistentLevel();
	if (PersistentLevel == nullptr)
	{
		throw("TS_UWorld_Queries_02 setup: required PersistentLevel is null");
	}
	const TArray<AActor>& Actors = PersistentLevel.GetActors();
	int32 FirstNum = Actors.Num();
	const TArray<AActor>& Alias = PersistentLevel.GetActors();
	int32 SecondNum = Alias.Num();
	return FirstNum == SecondNum && (FirstNum == 0 || Actors[0] == Alias[0]);
}
/** @end */
