/**
 * @version v1
 * @summary Audits Sequencer audio tracks for null sound assets, sections spilling past playback end, and invalid start offsets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-sequencer-audio-track-sync-missing-waves
 */
/**
 * @begin check-sequencer-audio-track-sync-missing-waves
 * @summary Inspects UMovieSceneAudioTrack and UMovieSceneAudioSection bounds across /Game/Cinematics LevelSequences.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics"), Assets, true);

FJsonArray AudioTrackIssues;
int32 ScannedAudioSections = 0;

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
	TRange<FFrameNumber> PlayRange = MovieScene.GetPlaybackRange();
	int32 PlayEndTick = PlayRange.GetUpperBoundValue().Value;

	TArray<UMovieSceneTrack> Tracks = MovieScene.GetTracks();
	for (int32 TrackIdx = 0; TrackIdx < Tracks.Num(); ++TrackIdx)
	{
		UMovieSceneAudioTrack AudioTrack = Cast<UMovieSceneAudioTrack>(Tracks[TrackIdx]);
		if (AudioTrack == nullptr)
		{
			continue;
		}

		TArray<UMovieSceneSection> Sections = AudioTrack.GetAllSections();
		for (int32 SecIdx = 0; SecIdx < Sections.Num(); ++SecIdx)
		{
			UMovieSceneAudioSection AudioSec = Cast<UMovieSceneAudioSection>(Sections[SecIdx]);
			if (AudioSec == nullptr)
			{
				continue;
			}

			ScannedAudioSections += 1;
			USoundBase Sound = AudioSec.GetSound();
			if (Sound == nullptr)
			{
				FJsonObject Entry;
				Entry.SetStringField("sequence", Sequence.GetPathName());
				Entry.SetStringField("issue", "NullSoundOnAudioSection");
				AudioTrackIssues.AddObject(Entry);
				continue;
			}

			TRange<FFrameNumber> SecRange = AudioSec.GetRange();
			bool bSpillsPastEnd = SecRange.HasUpperBound() && SecRange.GetUpperBoundValue().Value > PlayEndTick;
			float StartOffsetSec = float(TickRes.AsSeconds(AudioSec.GetStartOffset()));
			float SoundDuration = Sound.GetDuration();
			bool bOffsetPastDuration = SoundDuration > 0.0 && StartOffsetSec >= SoundDuration;

			if (bSpillsPastEnd || bOffsetPastDuration)
			{
				FJsonObject Entry;
				Entry.SetStringField("sequence", Sequence.GetPathName());
				Entry.SetStringField("sound", Sound.GetPathName());
				Entry.SetNumberField("startOffsetSeconds", StartOffsetSec);
				Entry.SetNumberField("soundDurationSeconds", SoundDuration);
				Entry.SetBoolField("spillsPastPlaybackEnd", bSpillsPastEnd);
				Entry.SetBoolField("offsetExceedsDuration", bOffsetPastDuration);
				AudioTrackIssues.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAudioSections", ScannedAudioSections);
Report.SetNumberField("issueCount", AudioTrackIssues.Num());
Report.SetArrayField("issues", AudioTrackIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Sequencer audio sections; found {} missing waves or timing overflows.", ScannedAudioSections, AudioTrackIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
