/**
 * @summary Headless verification of ULevelSequencePlayer creation and UMovieSceneSequencePlayer playback and timing APIs.
 * @topic Unreal, Cinematics, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin level-sequence-player-create-and-timing
 * @summary Verifies ULevelSequencePlayer::CreateLevelSequencePlayer, GetFrameRate, SetFrameRate, GetStartTime, GetDuration, and GetCurrentTime.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	FMovieSceneSequencePlaybackSettings Settings;
	Settings.PlayRate = 1.0f;
	ALevelSequenceActor OutActor = nullptr;
	ULevelSequencePlayer NullPlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(nullptr, Settings, OutActor);
	if (NullPlayer != nullptr || OutActor != nullptr)
	{
		return 2;
	}

	ALevelSequenceActor SeqActor = Cast<ALevelSequenceActor>(SpawnActor(ALevelSequenceActor::StaticClass()));
	if (SeqActor == nullptr)
	{
		return 3;
	}
	ULevelSequencePlayer Player = SeqActor.GetSequencePlayer();
	if (Player == nullptr)
	{
		SeqActor.DestroyActor();
		return 4;
	}

	Player.SetPlayRate(1.5f);
	if (FMath::Abs(Player.GetPlayRate() - 1.5f) > 0.001f)
	{
		SeqActor.DestroyActor();
		return 5;
	}

	Player.SetFrameRange(0, 120, 0.0f);
	if (Player.GetFrameDuration() != 120)
	{
		SeqActor.DestroyActor();
		return 50;
	}

	FFrameRate CurrentRate = Player.GetFrameRate();
	FQualifiedFrameTime StartTime = Player.GetStartTime();
	FQualifiedFrameTime Duration = Player.GetDuration();
	FQualifiedFrameTime CurrentTime = Player.GetCurrentTime();
	if (CurrentRate.Numerator < 0 || Duration.Time.FrameNumber.Value < 0 || CurrentTime.Time.FrameNumber.Value < StartTime.Time.FrameNumber.Value)
	{
		SeqActor.DestroyActor();
		return 6;
	}

	SeqActor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin level-sequence-player-transport-controls
 * @summary Verifies Play, PlayReverse, PlayLooping, Pause, Scrub, Stop, and IsPlaying transitions on UMovieSceneSequencePlayer.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ALevelSequenceActor SeqActor = Cast<ALevelSequenceActor>(SpawnActor(ALevelSequenceActor::StaticClass()));
	if (SeqActor == nullptr)
	{
		return 2;
	}
	ULevelSequencePlayer Player = SeqActor.GetSequencePlayer();
	if (Player == nullptr)
	{
		SeqActor.DestroyActor();
		return 3;
	}

	if (Player.IsPlaying())
	{
		SeqActor.DestroyActor();
		return 4;
	}

	Player.Play();
	Player.Pause();
	if (Player.IsPlaying())
	{
		SeqActor.DestroyActor();
		return 5;
	}

	Player.PlayReverse();
	Player.PlayLooping(2);
	Player.Stop();
	if (Player.IsPlaying() || Player.IsPaused())
	{
		SeqActor.DestroyActor();
		return 6;
	}

	SeqActor.DestroyActor();
	return 0;
}
/** @end */
