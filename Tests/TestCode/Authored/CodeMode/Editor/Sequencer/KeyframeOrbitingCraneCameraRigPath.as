/**
 * @version v1
 * @summary Samples a 180-degree ascending helical crane orbit around a focal actor and writes dense transform keyframes to a LevelSequence camera track.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * keyframe-orbiting-crane-camera-rig-path
 */
/**
 * @begin keyframe-orbiting-crane-camera-rig-path
 * @summary Creates LS_AI_CraneOrbitReveal, spawns and binds a crane ACineCameraActor, and writes 25 sampled helical orbit location and look-at rotation keyframes.
 * @topic CodeMode
 */
UWorld EditorWorld = GetCurrentWorld();
if (EditorWorld == nullptr)
{
	Throw("No active editor world is loaded.");
}

TArray<AActor> FocalActors;
GetAllActorsOfClassWithTag(FName("OrbitFocalSubject"), FocalActors);
if (FocalActors.Num() == 0)
{
	Throw("No actor tagged OrbitFocalSubject was found in the level.");
}

FVector FocalCenter = FocalActors[0].GetActorLocation() + FVector(0.0, 0.0, 120.0);

ULevelSequenceFactoryNew Factory = NewObject<ULevelSequenceFactoryNew>();
ULevelSequence Sequence = Cast<ULevelSequence>(
	UAssetToolsStatics::CreateAsset("LS_AI_CraneOrbitReveal", "/Game/Cinematics/Generated", ULevelSequence::StaticClass(), Factory)
);
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("Failed to create LS_AI_CraneOrbitReveal.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.SetDisplayRate(FFrameRate(24, 1));
MovieScene.SetTickResolutionDirectly(FFrameRate(24000, 1));
int32 TotalFrames = 144;
int32 TicksPerFrame = 1000;
MovieScene.SetPlaybackRange(FFrameNumber(0), TotalFrames * TicksPerFrame);

ACineCameraActor CraneCam = SpawnActor(ACineCameraActor::StaticClass(), FocalCenter + FVector(380.0, 0.0, 40.0), FRotator::ZeroRotator);
CraneCam.SetActorLabel("CineCam_CraneOrbit");
FGuid CamGuid = MovieScene.AddPossessable(CraneCam.GetActorNameOrLabel(), CraneCam.GetClass());
Sequence.BindPossessableObject(CamGuid, CraneCam, EditorWorld);

UMovieScene3DTransformTrack TransformTrack = MovieScene.AddTrack<UMovieScene3DTransformTrack>(CamGuid);
UMovieScene3DTransformSection Section = Cast<UMovieScene3DTransformSection>(TransformTrack.CreateNewSection());
Section.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(TotalFrames * TicksPerFrame)));
TransformTrack.AddSection(Section);

FMovieSceneDoubleChannel ChLocX = Section.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(0);
FMovieSceneDoubleChannel ChLocY = Section.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(1);
FMovieSceneDoubleChannel ChLocZ = Section.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(2);
FMovieSceneDoubleChannel ChRotRoll = Section.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(3);
FMovieSceneDoubleChannel ChRotPitch = Section.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(4);
FMovieSceneDoubleChannel ChRotYaw = Section.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(5);

int32 KeySteps = 24;
float OrbitRadius = 420.0f;
float StartZOffset = 30.0f;
float EndZOffset = 260.0f;
float Pi = 3.14159265f;

for (int32 Step = 0; Step <= KeySteps; ++Step)
{
	float Alpha = float(Step) / float(KeySteps);
	float AngleRad = Alpha * Pi;
	double PosX = FocalCenter.X + double(FMath::Cos(AngleRad) * OrbitRadius);
	double PosY = FocalCenter.Y + double(FMath::Sin(AngleRad) * OrbitRadius);
	double PosZ = FocalCenter.Z + double(FMath::Lerp(StartZOffset, EndZOffset, Alpha));

	FVector CamPos(PosX, PosY, PosZ);
	FRotator LookRot = (FocalCenter - CamPos).Rotation();
	FFrameNumber KeyTick(int32(Alpha * float(TotalFrames)) * TicksPerFrame);

	ChLocX.AddCubicKey(KeyTick, CamPos.X);
	ChLocY.AddCubicKey(KeyTick, CamPos.Y);
	ChLocZ.AddCubicKey(KeyTick, CamPos.Z);
	ChRotRoll.AddCubicKey(KeyTick, LookRot.Roll);
	ChRotPitch.AddCubicKey(KeyTick, LookRot.Pitch);
	ChRotYaw.AddCubicKey(KeyTick, LookRot.Yaw);
}

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetStringField("focalSubject", FocalActors[0].GetActorNameOrLabel());
Report.SetNumberField("sampleKeyCount", KeySteps + 1);
Report.SetNumberField("orbitArcDegrees", 180);
Report.SetNumberField("orbitRadiusCm", OrbitRadius);

UE_LOGFMT(LogAngelscript, Log, "Keyframed 180-degree ascending crane orbit ({} keys) around {}.", KeySteps + 1, FocalActors[0].GetActorNameOrLabel());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
