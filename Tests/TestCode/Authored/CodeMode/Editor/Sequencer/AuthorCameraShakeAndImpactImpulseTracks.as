/**
 * @version v1
 * @summary Authors a UMovieSceneCameraShakeTrack on a bound CineCameraActor with staggered explosion camera shake sections synced to detonation frames.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * author-camera-shake-and-impact-impulse-tracks
 */
/**
 * @begin author-camera-shake-and-impact-impulse-tracks
 * @summary Adds a UMovieSceneCameraShakeTrack to the primary camera in LS_AI_ActionImpact and schedules three scaled UCameraShakeBase impact bursts.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_ActionImpact"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_ActionImpact was not found.");
}

UClass ShakeClass = UClass::FindClass(FName("BP_CameraShake_HeavyExplosion_C"));
if (ShakeClass == nullptr)
{
	ShakeClass = UCameraShakeBase::StaticClass();
}

UWorld EditorWorld = GetCurrentWorld();
UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();

FGuid CamGuid;
bool bFoundCamera = false;
for (int32 Idx = 0; Idx < MovieScene.GetPossessableCount(); ++Idx)
{
	FMovieScenePossessable Poss = MovieScene.GetPossessable(Idx);
	TArray<UObject> BoundObjs;
	Sequence.LocateBoundObjects(Poss.GetGuid(), EditorWorld, BoundObjs);
	for (int32 BIdx = 0; BIdx < BoundObjs.Num(); ++BIdx)
	{
		if (Cast<ACineCameraActor>(BoundObjs[BIdx]) != nullptr)
		{
			CamGuid = Poss.GetGuid();
			bFoundCamera = true;
			break;
		}
	}
	if (bFoundCamera)
	{
		break;
	}
}

if (!bFoundCamera)
{
	Throw("No bound ACineCameraActor was found in LS_AI_ActionImpact.");
}

UMovieSceneCameraShakeTrack ShakeTrack = MovieScene.FindTrack<UMovieSceneCameraShakeTrack>(CamGuid);
if (ShakeTrack == nullptr)
{
	ShakeTrack = MovieScene.AddTrack<UMovieSceneCameraShakeTrack>(CamGuid);
}

TArray<int32> DetonationFrames;
DetonationFrames.Add(48);
DetonationFrames.Add(92);
DetonationFrames.Add(144);

TArray<float> ShakeScales;
ShakeScales.Add(1.4f);
ShakeScales.Add(0.85f);
ShakeScales.Add(1.8f);

int32 TicksPerFrame = 1000;
int32 BurstLengthFrames = 24;
FJsonArray ScheduledShakes;

for (int32 SIdx = 0; SIdx < DetonationFrames.Num(); ++SIdx)
{
	int32 StartFrame = DetonationFrames[SIdx];
	int32 EndFrame = StartFrame + BurstLengthFrames;

	UMovieSceneCameraShakeSection ShakeSec = Cast<UMovieSceneCameraShakeSection>(ShakeTrack.CreateNewSection());
	ShakeSec.ShakeData.ShakeClass = ShakeClass;
	ShakeSec.ShakeData.PlayScale = ShakeScales[SIdx];
	ShakeSec.SetRange(TRange<FFrameNumber>(FFrameNumber(StartFrame * TicksPerFrame), FFrameNumber(EndFrame * TicksPerFrame)));
	ShakeTrack.AddSection(ShakeSec);

	FJsonObject Entry;
	Entry.SetNumberField("startFrame", StartFrame);
	Entry.SetNumberField("endFrame", EndFrame);
	Entry.SetNumberField("playScale", ShakeScales[SIdx]);
	ScheduledShakes.AddObject(Entry);
}

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetStringField("shakeClass", ShakeClass.GetName());
Report.SetNumberField("shakeBurstCount", ScheduledShakes.Num());
Report.SetArrayField("shakes", ScheduledShakes);

UE_LOGFMT(LogAngelscript, Log, "Authored {} camera shake bursts on {}.", ScheduledShakes.Num(), Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
