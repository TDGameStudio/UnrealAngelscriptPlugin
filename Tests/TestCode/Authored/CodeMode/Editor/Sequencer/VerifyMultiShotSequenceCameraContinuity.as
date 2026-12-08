/**
 * @version v1
 * @summary Audits a LevelSequence CameraCutTrack for uncovered frame gaps, overlapping camera cuts, and unbound camera references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * verify-multi-shot-sequence-camera-continuity
 */
/**
 * @begin verify-multi-shot-sequence-camera-continuity
 * @summary Inspects UMovieSceneCameraCutSections across LS_AI_HeroDialogueIntro to report cut gaps, overlaps, invalid camera GUIDs, and total coverage ratio.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_HeroDialogueIntro"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_HeroDialogueIntro could not be loaded.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
UMovieSceneCameraCutTrack CutTrack = Cast<UMovieSceneCameraCutTrack>(MovieScene.GetCameraCutTrack());
if (CutTrack == nullptr)
{
	Throw(FString::Format("Sequence {} has no UMovieSceneCameraCutTrack.", Sequence.GetName()));
}

TArray<UMovieSceneSection> Sections = CutTrack.GetAllSections();
TArray<int32> StartTicks;
TArray<int32> EndTicks;
TArray<bool> ValidCameraFlags;

for (int32 Idx = 0; Idx < Sections.Num(); ++Idx)
{
	UMovieSceneCameraCutSection CutSec = Cast<UMovieSceneCameraCutSection>(Sections[Idx]);
	if (CutSec == nullptr)
	{
		continue;
	}

	TRange<FFrameNumber> Range = CutSec.GetRange();
	StartTicks.Add(Range.GetLowerBoundValue().GetValue());
	EndTicks.Add(Range.GetUpperBoundValue().GetValue());
	ValidCameraFlags.Add(CutSec.GetCameraBindingID().IsValid());
}

// Sort cut intervals by start tick using simple insertion sort on parallel arrays
for (int32 I = 1; I < StartTicks.Num(); ++I)
{
	int32 KeyStart = StartTicks[I];
	int32 KeyEnd = EndTicks[I];
	bool KeyValid = ValidCameraFlags[I];
	int32 J = I - 1;
	while (J >= 0 && StartTicks[J] > KeyStart)
	{
		StartTicks[J + 1] = StartTicks[J];
		EndTicks[J + 1] = EndTicks[J];
		ValidCameraFlags[J + 1] = ValidCameraFlags[J];
		J -= 1;
	}
	StartTicks[J + 1] = KeyStart;
	EndTicks[J + 1] = KeyEnd;
	ValidCameraFlags[J + 1] = KeyValid;
}

int32 GapCount = 0;
int32 OverlapCount = 0;
int32 InvalidBindingCount = 0;
FJsonArray IssuesJson;

for (int32 Idx = 0; Idx < StartTicks.Num(); ++Idx)
{
	if (!ValidCameraFlags[Idx])
	{
		InvalidBindingCount += 1;
		FJsonObject Issue;
		Issue.SetStringField("type", "invalidCameraBinding");
		Issue.SetNumberField("cutIndex", Idx);
		IssuesJson.AddObject(Issue);
	}

	if (Idx > 0)
	{
		if (StartTicks[Idx] > EndTicks[Idx - 1])
		{
			GapCount += 1;
			FJsonObject Issue;
			Issue.SetStringField("type", "frameGap");
			Issue.SetNumberField("fromTick", EndTicks[Idx - 1]);
			Issue.SetNumberField("toTick", StartTicks[Idx]);
			IssuesJson.AddObject(Issue);
		}
		else if (StartTicks[Idx] < EndTicks[Idx - 1])
		{
			OverlapCount += 1;
			FJsonObject Issue;
			Issue.SetStringField("type", "frameOverlap");
			Issue.SetNumberField("overlapTicks", EndTicks[Idx - 1] - StartTicks[Idx]);
			IssuesJson.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetNumberField("cutCount", StartTicks.Num());
Report.SetNumberField("gapCount", GapCount);
Report.SetNumberField("overlapCount", OverlapCount);
Report.SetNumberField("invalidBindingCount", InvalidBindingCount);
Report.SetBoolField("continuityClean", GapCount == 0 && OverlapCount == 0 && InvalidBindingCount == 0);
Report.SetArrayField("issues", IssuesJson);

UE_LOGFMT(LogAngelscript, Log, "Camera continuity audit on {}: {} cuts, {} gaps, {} overlaps, {} invalid bindings.", Sequence.GetName(), StartTicks.Num(), GapCount, OverlapCount, InvalidBindingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
