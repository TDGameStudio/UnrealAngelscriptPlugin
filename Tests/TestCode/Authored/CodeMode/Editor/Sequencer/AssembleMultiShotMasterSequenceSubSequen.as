/**
 * @version v1
 * @summary Assembles a Master LevelSequence with a UMovieSceneCinematicShotTrack stitching discovered shot sub-sequences back-to-back with handle frames.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * assemble-multi-shot-master-sequence-with-sub-sequences
 */
/**
 * @begin assemble-multi-shot-master-sequence-with-sub-sequences
 * @summary Discovers Shot_* ULevelSequence assets under /Game/Cinematics/Shots, creates LS_Master_Act01, and places contiguous UMovieSceneCinematicShotSections.
 * @topic CodeMode
 */
TArray<FAssetData> ShotAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics/Shots"), ShotAssets, false);

TArray<ULevelSequence> ShotSequences;
for (int32 Index = 0; Index < ShotAssets.Num(); ++Index)
{
	ULevelSequence ShotSeq = Cast<ULevelSequence>(ShotAssets[Index].GetAsset());
	if (ShotSeq != nullptr && ShotSeq.GetMovieScene() != nullptr)
	{
		ShotSequences.Add(ShotSeq);
	}
}

if (ShotSequences.Num() == 0)
{
	Throw("No shot ULevelSequence assets were found under /Game/Cinematics/Shots.");
}

ULevelSequenceFactoryNew Factory = NewObject<ULevelSequenceFactoryNew>();
ULevelSequence MasterSeq = Cast<ULevelSequence>(
	UAssetToolsStatics::CreateAsset("LS_Master_Act01", "/Game/Cinematics/Generated", ULevelSequence::StaticClass(), Factory)
);
if (MasterSeq == nullptr || MasterSeq.GetMovieScene() == nullptr)
{
	Throw("Failed to create Master LevelSequence LS_Master_Act01.");
}

UMovieScene MasterScene = MasterSeq.GetMovieScene();
MasterScene.SetDisplayRate(FFrameRate(24, 1));
MasterScene.SetTickResolutionDirectly(FFrameRate(24000, 1));

UMovieSceneCinematicShotTrack ShotTrack = MasterScene.AddTrack<UMovieSceneCinematicShotTrack>();
int32 CursorTick = 0;
int32 HandleFrames = 12;
int32 TicksPerFrame = 1000;
FJsonArray AssembledShots;

for (int32 SIdx = 0; SIdx < ShotSequences.Num(); ++SIdx)
{
	ULevelSequence SubShot = ShotSequences[SIdx];
	TRange<FFrameNumber> SubRange = SubShot.GetMovieScene().GetPlaybackRange();
	int32 SubLengthTicks = SubRange.GetUpperBoundValue().GetValue() - SubRange.GetLowerBoundValue().GetValue();
	if (SubLengthTicks <= 0)
	{
		SubLengthTicks = 96 * TicksPerFrame;
	}

	int32 TrimmedLength = FMath::Max(24 * TicksPerFrame, SubLengthTicks - (HandleFrames * 2 * TicksPerFrame));
	int32 StartTick = CursorTick;
	int32 EndTick = StartTick + TrimmedLength;

	UMovieSceneCinematicShotSection ShotSection = Cast<UMovieSceneCinematicShotSection>(ShotTrack.CreateNewSection());
	ShotSection.SetSequence(SubShot);
	ShotSection.SetShotDisplayName(SubShot.GetName());
	ShotSection.SetRange(TRange<FFrameNumber>(FFrameNumber(StartTick), FFrameNumber(EndTick)));
	ShotSection.Parameters.StartFrameOffset = FFrameNumber(HandleFrames * TicksPerFrame);
	ShotTrack.AddSection(ShotSection);

	FJsonObject ShotJson;
	ShotJson.SetStringField("shotName", SubShot.GetName());
	ShotJson.SetNumberField("masterStartFrame", StartTick / TicksPerFrame);
	ShotJson.SetNumberField("masterEndFrame", EndTick / TicksPerFrame);
	ShotJson.SetNumberField("handleFrames", HandleFrames);
	AssembledShots.AddObject(ShotJson);

	CursorTick = EndTick;
}

MasterScene.SetPlaybackRange(FFrameNumber(0), CursorTick);
MasterSeq.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("masterSequence", MasterSeq.GetPathName());
Report.SetNumberField("shotCount", AssembledShots.Num());
Report.SetNumberField("totalMasterFrames", CursorTick / TicksPerFrame);
Report.SetArrayField("shots", AssembledShots);

UE_LOGFMT(LogAngelscript, Log, "Assembled master sequence {} with {} contiguous shots ({} frames).", MasterSeq.GetPathName(), AssembledShots.Num(), CursorTick / TicksPerFrame);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
