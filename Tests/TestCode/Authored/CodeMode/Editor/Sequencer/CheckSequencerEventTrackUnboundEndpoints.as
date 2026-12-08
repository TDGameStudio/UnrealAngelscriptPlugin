/**
 * @version v1
 * @summary Audits Sequencer EventTracks for unbound trigger payloads and missing compiled Director Blueprint functions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-sequencer-event-track-unbound-endpoints
 */
/**
 * @begin check-sequencer-event-track-unbound-endpoints
 * @summary Inspects UMovieSceneEventTriggerSection event channels across /Game/Cinematics for null CompiledFunction pointers.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics"), Assets, true);

FJsonArray BrokenEvents;
int32 ScannedEventKeys = 0;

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

	TArray<UMovieSceneSection> Sections = MovieScene.GetAllSections();
	for (int32 SecIdx = 0; SecIdx < Sections.Num(); ++SecIdx)
	{
		UMovieSceneEventTriggerSection EventSec = Cast<UMovieSceneEventTriggerSection>(Sections[SecIdx]);
		if (EventSec == nullptr)
		{
			continue;
		}

		TArray<FFrameNumber> KeyTimes;
		TArray<FMovieSceneEvent> EventPayloads;
		SequencerAudit::GetEventTriggerKeys(EventSec, KeyTimes, EventPayloads);

		for (int32 KeyIdx = 0; KeyIdx < EventPayloads.Num(); ++KeyIdx)
		{
			ScannedEventKeys += 1;
			FMovieSceneEvent Payload = EventPayloads[KeyIdx];
			bool bMissingFunction = Payload.Ptrs.Function == nullptr;

			if (bMissingFunction)
			{
				FJsonObject Entry;
				Entry.SetStringField("sequence", Sequence.GetPathName());
				Entry.SetNumberField("frameTick", KeyIdx < KeyTimes.Num() ? KeyTimes[KeyIdx].Value : 0);
				Entry.SetStringField("issue", "UnboundOrUncompiledEventEndpoint");
				BrokenEvents.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedEventKeys", ScannedEventKeys);
Report.SetNumberField("brokenEventCount", BrokenEvents.Num());
Report.SetArrayField("brokenEvents", BrokenEvents);

if (BrokenEvents.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Sequencer event trigger keys with null compiled Director functions.", BrokenEvents.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Audited {} Sequencer event triggers; detected {} broken endpoints.", ScannedEventKeys, BrokenEvents.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
