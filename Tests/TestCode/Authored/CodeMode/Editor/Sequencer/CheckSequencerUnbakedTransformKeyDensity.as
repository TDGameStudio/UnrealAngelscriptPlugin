/**
 * @version v1
 * @summary Audits Sequencer 3D transform tracks for over-dense unbaked mocap keyframe curves exceeding 120 keys per second.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-sequencer-unbaked-transform-key-density
 */
/**
 * @begin check-sequencer-unbaked-transform-key-density
 * @summary Measures double-channel keyframe density across UMovieScene3DTransformSection curves to flag key-reduction candidates.
 * @topic CodeMode
 */
float MaxKeysPerSecond = 120.0;
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics"), Assets, true);

FJsonArray DenseTracks;
int32 ScannedTransformSections = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	ULevelSequence Sequence = Cast<ULevelSequence>(Assets[Index].GetAsset());
	if (Sequence == nullptr)
	{
		continue;
	}

	UMovieScene MovieScene = Sequence.GetMovieScene();
	if (MovieScene == nullptr)
	{
		continue;
	}

	FFrameRate TickRes = MovieScene.GetTickResolution();
	TArray<UMovieSceneSection> AllSections = MovieScene.GetAllSections();

	for (int32 SecIdx = 0; SecIdx < AllSections.Num(); ++SecIdx)
	{
		UMovieScene3DTransformSection XformSec = Cast<UMovieScene3DTransformSection>(AllSections[SecIdx]);
		if (XformSec == nullptr)
		{
			continue;
		}

		ScannedTransformSections += 1;
		TRange<FFrameNumber> SecRange = XformSec.GetRange();
		if (!SecRange.HasLowerBound() || !SecRange.HasUpperBound())
		{
			continue;
		}

		float DurationSec = float(TickRes.AsSeconds(SecRange.GetUpperBoundValue() - SecRange.GetLowerBoundValue()));
		if (DurationSec <= 0.1)
		{
			continue;
		}

		int32 MaxChannelKeys = 0;
		int32 TotalKeys = 0;
		TArray<UMovieSceneScriptingChannel> Channels = XformSec.GetAllChannels();
		for (int32 ChIdx = 0; ChIdx < Channels.Num(); ++ChIdx)
		{
			UMovieSceneScriptingDoubleChannel DoubleCh = Cast<UMovieSceneScriptingDoubleChannel>(Channels[ChIdx]);
			if (DoubleCh == nullptr)
			{
				continue;
			}
			int32 KeyCount = DoubleCh.GetNumKeys();
			TotalKeys += KeyCount;
			if (KeyCount > MaxChannelKeys)
			{
				MaxChannelKeys = KeyCount;
			}
		}

		float PeakDensity = float(MaxChannelKeys) / DurationSec;
		if (PeakDensity > MaxKeysPerSecond)
		{
			FJsonObject Entry;
			Entry.SetStringField("sequence", Sequence.GetPathName());
			Entry.SetNumberField("durationSeconds", DurationSec);
			Entry.SetNumberField("peakChannelKeys", MaxChannelKeys);
			Entry.SetNumberField("totalTransformKeys", TotalKeys);
			Entry.SetNumberField("peakKeysPerSecond", PeakDensity);
			DenseTracks.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTransformSections", ScannedTransformSections);
Report.SetNumberField("maxKeysPerSecondBudget", MaxKeysPerSecond);
Report.SetNumberField("overDenseSectionCount", DenseTracks.Num());
Report.SetArrayField("overDenseSections", DenseTracks);

UE_LOGFMT(LogAngelscript, Log, "Audited key density on {} 3D transform sections; flagged {} exceeding {} keys/sec.", ScannedTransformSections, DenseTracks.Num(), MaxKeysPerSecond);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
