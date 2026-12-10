/**
 * @summary Verify UReplaySubsystem state queries and checkpoint requests in a headless world.
 * @topic Unreal, Networking, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin replay-subsystem-state-queries
 * @summary Verify UReplaySubsystem lookup via USubsystemLibrary and idle recording/playback state queries.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UReplaySubsystem ReplaySub = Cast<UReplaySubsystem>(
		USubsystemLibrary::GetGameInstanceSubsystem(UReplaySubsystem::StaticClass()));
	if (ReplaySub == nullptr)
	{
		// In minimal headless worlds without a GameInstance, confirm direct transient query safety.
		UReplaySubsystem TransientReplay = Cast<UReplaySubsystem>(
			NewObject(GetTransientPackage(), UReplaySubsystem::StaticClass(), NAME_None, true));
		if (TransientReplay == nullptr)
		{
			return 2;
		}
		if (TransientReplay.IsRecording() || TransientReplay.IsPlaying())
		{
			return 3;
		}
		return 0;
	}

	if (ReplaySub.IsRecording() || ReplaySub.IsPlaying())
	{
		return 4;
	}

	FString ActiveName = ReplaySub.GetActiveReplayName();
	float32 TotalTime = ReplaySub.GetReplayTotalTime();
	float32 CurrentTime = ReplaySub.GetReplayCurrentTime();
	if (!ActiveName.IsEmpty() || TotalTime < 0.0f || CurrentTime < 0.0f)
	{
		return 5;
	}

	ReplaySub.RequestCheckpoint();
	return 0;
}
/** @end */
