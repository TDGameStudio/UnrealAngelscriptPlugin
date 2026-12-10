/**
 * @summary Headless verification of ALevelSequenceActor, UMovieSceneSection, ULevelSequenceDirector, and ULevelSequenceShotMetaDataLibrary.
 * @topic Unreal, Cinematics, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin level-sequence-actor-sequence-and-bindings
 * @summary Verifies ALevelSequenceActor SetSequence, GetSequence, PlaybackSettings inspection, SetBinding, SetBindingByTag, and AddBinding.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ALevelSequenceActor SeqActor = Cast<ALevelSequenceActor>(SpawnActor(ALevelSequenceActor::StaticClass()));
	AActor TargetActor = SpawnActor(AActor::StaticClass());
	if (SeqActor == nullptr || TargetActor == nullptr)
	{
		return 2;
	}

	SeqActor.SetSequence(nullptr);
	if (SeqActor.GetSequence() != nullptr)
	{
		return 4;
	}
	if (SeqActor.GetSequencePlayer() == nullptr)
	{
		return 40;
	}

	float32 InitialRate = SeqActor.PlaybackSettings.PlayRate;
	if (InitialRate <= 0.0f)
	{
		return 5;
	}

	FMovieSceneObjectBindingID EmptyBinding;
	TArray<AActor> BoundActors;
	BoundActors.Add(TargetActor);
	SeqActor.SetBinding(EmptyBinding, BoundActors, false);
	SeqActor.SetBindingByTag(FName("MissingSequenceTag"), BoundActors, false);
	SeqActor.AddBinding(EmptyBinding, TargetActor, false);

	TargetActor.DestroyActor();
	SeqActor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin movie-scene-section-completion-blend-and-row
 * @summary Verifies UMovieSceneSection GetCompletionMode, SetCompletionMode, GetBlendType, SetBlendType, GetRowIndex, and SetRowIndex.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UMovieSceneFloatSection Section = Cast<UMovieSceneFloatSection>(NewObject(GetTransientPackage(), UMovieSceneFloatSection::StaticClass()));
	if (Section == nullptr)
	{
		return 2;
	}

	Section.SetCompletionMode(EMovieSceneCompletionMode::KeepState);
	if (Section.GetCompletionMode() != EMovieSceneCompletionMode::KeepState)
	{
		return 3;
	}

	Section.SetCompletionMode(EMovieSceneCompletionMode::RestoreState);
	if (Section.GetCompletionMode() != EMovieSceneCompletionMode::RestoreState)
	{
		return 4;
	}

	Section.SetBlendType(EMovieSceneBlendType::Absolute);
	FOptionalMovieSceneBlendType BlendType = Section.GetBlendType();
	if (!BlendType.bIsValid || BlendType.BlendType != EMovieSceneBlendType::Absolute)
	{
		return 5;
	}

	Section.SetRowIndex(3);
	if (Section.GetRowIndex() != 3)
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin level-sequence-director-and-shot-metadata
 * @summary Verifies ULevelSequenceDirector timing and binding queries and ULevelSequenceShotMetaDataLibrary queries on a transient sequence.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ULevelSequenceDirector Director = Cast<ULevelSequenceDirector>(NewObject(GetTransientPackage(), ULevelSequenceDirector::StaticClass()));
	ULevelSequence Sequence = Cast<ULevelSequence>(NewObject(GetTransientPackage(), ULevelSequence::StaticClass()));
	if (Director == nullptr || Sequence == nullptr)
	{
		return 2;
	}

	FQualifiedFrameTime RootTime = Director.GetRootSequenceTime();
	FQualifiedFrameTime CurrentTime = Director.GetCurrentTime();
	if (RootTime.Time.FrameNumber.Value < 0 || CurrentTime.Time.FrameNumber.Value < 0)
	{
		return 3;
	}

	FMovieSceneObjectBindingID EmptyBinding;
	TArray<UObject> BoundObjects = Director.GetBoundObjects(EmptyBinding);
	if (BoundObjects.Num() != 0)
	{
		return 4;
	}

	bool bNoGood = true;
	if (ULevelSequenceShotMetaDataLibrary::GetIsNoGood(Sequence, bNoGood))
	{
		return 5;
	}
	if (ULevelSequenceShotMetaDataLibrary::HasIsNoGood(Sequence))
	{
		return 6;
	}

	bool bFlagged = true;
	if (ULevelSequenceShotMetaDataLibrary::GetIsFlagged(Sequence, bFlagged))
	{
		return 7;
	}
	if (ULevelSequenceShotMetaDataLibrary::HasIsFlagged(Sequence))
	{
		return 8;
	}

	return 0;
}
/** @end */
