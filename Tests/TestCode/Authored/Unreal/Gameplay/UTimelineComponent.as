/**
 * @summary Covers UTimelineComponent playback controls, direction, looping, rate, length, and position mutators.
 * @topic Unreal, Gameplay, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin timeline-playback-and-direction-controls
 * @summary Verifies Play, PlayFromStart, Reverse, ReverseFromEnd, Stop, IsPlaying, and IsReversing state transitions.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UTimelineComponent Timeline = UTimelineComponent::Create(Host, FName("PlaybackTimeline"));
	if (Timeline == nullptr)
	{
		return 3;
	}

	Timeline.SetTimelineLengthMode(ETimelineLengthMode::TL_TimelineLength);
	Timeline.SetTimelineLength(4.0f);
	if (Timeline.IsPlaying())
	{
		return 4;
	}

	Timeline.PlayFromStart();
	if (!Timeline.IsPlaying() || Timeline.IsReversing())
	{
		return 5;
	}
	if (FMath::Abs(Timeline.GetPlaybackPosition() - 0.0f) > 0.01f)
	{
		return 6;
	}

	Timeline.Reverse();
	if (!Timeline.IsPlaying() || !Timeline.IsReversing())
	{
		return 7;
	}

	Timeline.ReverseFromEnd();
	if (!Timeline.IsPlaying() || !Timeline.IsReversing())
	{
		return 8;
	}
	if (FMath::Abs(Timeline.GetPlaybackPosition() - 4.0f) > 0.01f)
	{
		return 9;
	}

	Timeline.Stop();
	if (Timeline.IsPlaying())
	{
		return 10;
	}

	Timeline.Play();
	if (!Timeline.IsPlaying() || Timeline.IsReversing())
	{
		return 11;
	}

	Timeline.Stop();
	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin timeline-position-looping-rate-and-length
 * @summary Verifies SetPlaybackPosition, SetNewTime, SetLooping, SetPlayRate, SetTimelineLength, and scaled length queries.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(50.0, 0.0, 0.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UTimelineComponent Timeline = UTimelineComponent::Create(Host, FName("ConfigTimeline"));
	if (Timeline == nullptr)
	{
		return 3;
	}

	Timeline.SetTimelineLengthMode(ETimelineLengthMode::TL_TimelineLength);
	Timeline.SetTimelineLength(5.0f);
	if (FMath::Abs(Timeline.GetTimelineLength() - 5.0f) > 0.01f)
	{
		return 4;
	}

	Timeline.SetPlayRate(2.0f);
	if (FMath::Abs(Timeline.GetPlayRate() - 2.0f) > 0.01f)
	{
		return 5;
	}
	if (FMath::Abs(Timeline.GetScaledTimelineLength() - 2.5f) > 0.01f)
	{
		return 6;
	}

	Timeline.SetLooping(true);
	if (!Timeline.IsLooping())
	{
		return 7;
	}
	Timeline.SetLooping(false);
	if (Timeline.IsLooping())
	{
		return 8;
	}

	Timeline.SetPlaybackPosition(1.75f, false, false);
	if (FMath::Abs(Timeline.GetPlaybackPosition() - 1.75f) > 0.01f)
	{
		return 9;
	}

	Timeline.SetNewTime(3.25f);
	if (FMath::Abs(Timeline.GetPlaybackPosition() - 3.25f) > 0.01f)
	{
		return 10;
	}

	Timeline.SetIgnoreTimeDilation(true);
	if (!Timeline.GetIgnoreTimeDilation())
	{
		return 11;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */
