/**
 * @version v1
 * @summary Builds a 30fps 360-degree product turntable LevelSequence with linear yaw rotation on a hero showcase mesh and a locked studio CineCamera cut.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * build-product-turntable-showcase-sequence
 */
/**
 * @begin build-product-turntable-showcase-sequence
 * @summary Creates LS_AI_ProductTurntable, binds the ShowcaseSubject actor, keys linear 0-to-360 yaw over 300 frames, and frames a studio 85mm CineCameraActor.
 * @topic CodeMode
 */
UWorld EditorWorld = GetCurrentWorld();
if (EditorWorld == nullptr)
{
	Throw("No active editor world is loaded.");
}

TArray<AActor> Subjects;
GetAllActorsOfClassWithTag(FName("ShowcaseSubject"), Subjects);
if (Subjects.Num() == 0)
{
	Throw("No actor tagged ShowcaseSubject was found in the level.");
}

AActor Subject = Subjects[0];
FVector SubjectOrigin;
FVector SubjectExtent;
Subject.GetActorBounds(false, SubjectOrigin, SubjectExtent);
double Radius = SubjectExtent.Size();

ULevelSequenceFactoryNew Factory = NewObject<ULevelSequenceFactoryNew>();
ULevelSequence Sequence = Cast<ULevelSequence>(
	UAssetToolsStatics::CreateAsset("LS_AI_ProductTurntable", "/Game/Cinematics/Generated", ULevelSequence::StaticClass(), Factory)
);
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("Failed to create LS_AI_ProductTurntable.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.SetDisplayRate(FFrameRate(30, 1));
MovieScene.SetTickResolutionDirectly(FFrameRate(30000, 1));
int32 TotalFrames = 300;
int32 TicksPerFrame = 1000;
MovieScene.SetPlaybackRange(FFrameNumber(0), TotalFrames * TicksPerFrame);

// Bind subject and key 0 -> 360 linear yaw rotation
FGuid SubjectGuid = MovieScene.AddPossessable(Subject.GetActorNameOrLabel(), Subject.GetClass());
Sequence.BindPossessableObject(SubjectGuid, Subject, EditorWorld);

UMovieScene3DTransformTrack SubjectTrack = MovieScene.AddTrack<UMovieScene3DTransformTrack>(SubjectGuid);
UMovieScene3DTransformSection SubjectSec = Cast<UMovieScene3DTransformSection>(SubjectTrack.CreateNewSection());
SubjectSec.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(TotalFrames * TicksPerFrame)));
SubjectTrack.AddSection(SubjectSec);

FRotator BaseRot = Subject.GetActorRotation();
FMovieSceneDoubleChannel YawChannel = SubjectSec.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(5);
YawChannel.AddLinearKey(FFrameNumber(0), BaseRot.Yaw);
YawChannel.AddLinearKey(FFrameNumber(TotalFrames * TicksPerFrame), BaseRot.Yaw + 360.0);

// Spawn locked studio 85mm camera and assign CameraCut
FVector CamPos = SubjectOrigin + FVector(-FMath::Max(220.0, Radius * 3.2), 0.0, SubjectExtent.Z * 0.35);
FRotator CamRot = (SubjectOrigin - CamPos).Rotation();
ACineCameraActor StudioCam = SpawnActor(ACineCameraActor::StaticClass(), CamPos, CamRot);
StudioCam.SetActorLabel("CineCam_StudioTurntable");
StudioCam.GetCineCameraComponent().CurrentFocalLength = 85.0f;
StudioCam.GetCineCameraComponent().CurrentAperture = 4.0f;

FGuid CamGuid = MovieScene.AddPossessable(StudioCam.GetActorNameOrLabel(), StudioCam.GetClass());
Sequence.BindPossessableObject(CamGuid, StudioCam, EditorWorld);

UMovieSceneCameraCutTrack CutTrack = Cast<UMovieSceneCameraCutTrack>(MovieScene.AddCameraCutTrack(UMovieSceneCameraCutTrack::StaticClass()));
UMovieSceneCameraCutSection CutSec = Cast<UMovieSceneCameraCutSection>(CutTrack.CreateNewSection());
CutSec.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(TotalFrames * TicksPerFrame)));
CutSec.SetCameraBindingID(FMovieSceneObjectBindingID(CamGuid));
CutTrack.AddSection(CutSec);

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetStringField("subjectActor", Subject.GetActorNameOrLabel());
Report.SetNumberField("fps", 30);
Report.SetNumberField("durationFrames", TotalFrames);
Report.SetNumberField("cameraDistanceCm", CamPos.Distance(SubjectOrigin));

UE_LOGFMT(LogAngelscript, Log, "Built 360-degree product turntable sequence {} for {}.", Sequence.GetPathName(), Subject.GetActorNameOrLabel());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
