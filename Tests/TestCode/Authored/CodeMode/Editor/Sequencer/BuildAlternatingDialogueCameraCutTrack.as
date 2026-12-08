/**
 * @version v1
 * @summary Builds a UMovieSceneCameraCutTrack in a dialogue LevelSequence with alternating Master, OTS-A, and OTS-B camera cuts aligned to beat frames.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * build-alternating-dialogue-camera-cut-track
 */
/**
 * @begin build-alternating-dialogue-camera-cut-track
 * @summary Loads LS_AI_HeroDialogueIntro, resolves three DialogueCameraRig bindings, and populates contiguous alternating UMovieSceneCameraCutSections.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_HeroDialogueIntro"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_HeroDialogueIntro could not be loaded.");
}

UWorld EditorWorld = GetCurrentWorld();
if (EditorWorld == nullptr)
{
	Throw("No active editor world is loaded.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();

// Bind dialogue rig cameras from world
TArray<AActor> CamActors;
GetAllActorsOfClassWithTag(FName("DialogueCameraRig"), CamActors);
if (CamActors.Num() < 2)
{
	Throw("At least 2 DialogueCameraRig ACineCameraActors are required in the level.");
}

TArray<FGuid> CameraGuids;
TArray<FString> CameraNames;
for (int32 Idx = 0; Idx < CamActors.Num(); ++Idx)
{
	FGuid CamGuid = MovieScene.AddPossessable(CamActors[Idx].GetActorNameOrLabel(), CamActors[Idx].GetClass());
	Sequence.BindPossessableObject(CamGuid, CamActors[Idx], EditorWorld);
	CameraGuids.Add(CamGuid);
	CameraNames.Add(CamActors[Idx].GetActorNameOrLabel());
}

UMovieSceneCameraCutTrack CutTrack = Cast<UMovieSceneCameraCutTrack>(MovieScene.GetCameraCutTrack());
if (CutTrack == nullptr)
{
	CutTrack = Cast<UMovieSceneCameraCutTrack>(MovieScene.AddCameraCutTrack(UMovieSceneCameraCutTrack::StaticClass()));
}
CutTrack.RemoveAllAnimationData();

// Dialogue cut schedule in 24fps frames (converted to 24000 tick resolution = * 1000)
TArray<int32> CutStartFrames;
CutStartFrames.Add(0);
CutStartFrames.Add(48);
CutStartFrames.Add(112);
CutStartFrames.Add(176);
CutStartFrames.Add(216);

TArray<int32> CutEndFrames;
CutEndFrames.Add(48);
CutEndFrames.Add(112);
CutEndFrames.Add(176);
CutEndFrames.Add(216);
CutEndFrames.Add(240);

int32 TicksPerFrame = 1000;
FJsonArray CutsJson;
for (int32 CutIdx = 0; CutIdx < CutStartFrames.Num(); ++CutIdx)
{
	int32 CamChoice = CutIdx % CameraGuids.Num();
	UMovieSceneCameraCutSection CutSection = Cast<UMovieSceneCameraCutSection>(CutTrack.CreateNewSection());
	CutSection.SetRange(TRange<FFrameNumber>(
		FFrameNumber(CutStartFrames[CutIdx] * TicksPerFrame),
		FFrameNumber(CutEndFrames[CutIdx] * TicksPerFrame)
	));
	CutSection.SetCameraBindingID(FMovieSceneObjectBindingID(CameraGuids[CamChoice]));
	CutTrack.AddSection(CutSection);

	FJsonObject Entry;
	Entry.SetNumberField("cutIndex", CutIdx);
	Entry.SetNumberField("startFrame", CutStartFrames[CutIdx]);
	Entry.SetNumberField("endFrame", CutEndFrames[CutIdx]);
	Entry.SetStringField("cameraLabel", CameraNames[CamChoice]);
	CutsJson.AddObject(Entry);
}

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetNumberField("boundCameraCount", CameraGuids.Num());
Report.SetNumberField("cutSectionCount", CutsJson.Num());
Report.SetArrayField("cuts", CutsJson);

UE_LOGFMT(LogAngelscript, Log, "Populated {} alternating camera cut sections in {}.", CutsJson.Num(), Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
