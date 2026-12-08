/**
 * @version v1
 * @summary Authors a cubic-interpolated dolly push-in UMovieScene3DTransformTrack on a bound CineCameraActor inside a LevelSequence.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * keyframe-dolly-push-in-camera-transform-track
 */
/**
 * @begin keyframe-dolly-push-in-camera-transform-track
 * @summary Adds a 3D transform track to the first camera possessable in LS_AI_HeroDialogueIntro and keys a 180cm forward dolly push-in with ease-in/out tangents.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_HeroDialogueIntro"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_HeroDialogueIntro was not found.");
}

UWorld EditorWorld = GetCurrentWorld();
UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();

FGuid TargetCamGuid;
ACineCameraActor TargetCam = nullptr;

for (int32 Idx = 0; Idx < MovieScene.GetPossessableCount(); ++Idx)
{
	FMovieScenePossessable Poss = MovieScene.GetPossessable(Idx);
	TArray<UObject> BoundObjs;
	Sequence.LocateBoundObjects(Poss.GetGuid(), EditorWorld, BoundObjs);
	for (int32 BIdx = 0; BIdx < BoundObjs.Num(); ++BIdx)
	{
		ACineCameraActor Cam = Cast<ACineCameraActor>(BoundObjs[BIdx]);
		if (Cam != nullptr)
		{
			TargetCam = Cam;
			TargetCamGuid = Poss.GetGuid();
			break;
		}
	}
	if (TargetCam != nullptr)
	{
		break;
	}
}

if (TargetCam == nullptr)
{
	Throw("No bound ACineCameraActor possessable was found in LS_AI_HeroDialogueIntro.");
}

UMovieScene3DTransformTrack TransformTrack = MovieScene.FindTrack<UMovieScene3DTransformTrack>(TargetCamGuid);
if (TransformTrack == nullptr)
{
	TransformTrack = MovieScene.AddTrack<UMovieScene3DTransformTrack>(TargetCamGuid);
}

UMovieScene3DTransformSection Section = Cast<UMovieScene3DTransformSection>(TransformTrack.CreateNewSection());
int32 TicksPerFrame = 1000;
FFrameNumber StartTick(0);
FFrameNumber EndTick(120 * TicksPerFrame);
Section.SetRange(TRange<FFrameNumber>(StartTick, EndTick));
TransformTrack.AddSection(Section);

FVector StartLoc = TargetCam.GetActorLocation();
FVector EndLoc = StartLoc + TargetCam.GetActorForwardVector() * 180.0;
FRotator StartRot = TargetCam.GetActorRotation();
FRotator EndRot = StartRot + FRotator(-3.0, 0.0, 0.0);

FMovieSceneDoubleChannel LocX = Section.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(0);
FMovieSceneDoubleChannel LocY = Section.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(1);
FMovieSceneDoubleChannel LocZ = Section.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(2);
FMovieSceneDoubleChannel RotPitch = Section.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(4);

LocX.AddCubicKey(StartTick, StartLoc.X);
LocX.AddCubicKey(EndTick, EndLoc.X);
LocY.AddCubicKey(StartTick, StartLoc.Y);
LocY.AddCubicKey(EndTick, EndLoc.Y);
LocZ.AddCubicKey(StartTick, StartLoc.Z);
LocZ.AddCubicKey(EndTick, EndLoc.Z);
RotPitch.AddCubicKey(StartTick, StartRot.Pitch);
RotPitch.AddCubicKey(EndTick, EndRot.Pitch);

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetStringField("cameraLabel", TargetCam.GetActorNameOrLabel());
Report.SetNumberField("pushInDistanceCm", 180.0);
Report.SetNumberField("durationFrames", 120);

UE_LOGFMT(LogAngelscript, Log, "Keyframed 180cm cubic dolly push-in on {} across 120 frames.", TargetCam.GetActorNameOrLabel());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
