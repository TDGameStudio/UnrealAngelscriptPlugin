/**
 * @version v1
 * @summary Animates CineCameraComponent focal length and manual focus distance tracks in a LevelSequence to perform a foreground-to-background rack focus.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * animate-cine-camera-focal-length-and-rack-focus
 */
/**
 * @begin animate-cine-camera-focal-length-and-rack-focus
 * @summary Adds CurrentFocalLength and FocusSettings.ManualFocusDistance float tracks on a bound UCineCameraComponent and keyframes a 50mm-to-85mm rack focus pull.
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

// Locate bound camera and bind its UCineCameraComponent child
FGuid CamCompGuid;
UCineCameraComponent CineComp = nullptr;

for (int32 Idx = 0; Idx < MovieScene.GetPossessableCount(); ++Idx)
{
	FMovieScenePossessable Poss = MovieScene.GetPossessable(Idx);
	TArray<UObject> BoundObjs;
	Sequence.LocateBoundObjects(Poss.GetGuid(), EditorWorld, BoundObjs);
	for (int32 BIdx = 0; BIdx < BoundObjs.Num(); ++BIdx)
	{
		ACineCameraActor CamActor = Cast<ACineCameraActor>(BoundObjs[BIdx]);
		if (CamActor != nullptr && CamActor.GetCineCameraComponent() != nullptr)
		{
			CineComp = CamActor.GetCineCameraComponent();
			CamCompGuid = MovieScene.AddPossessable(CineComp.GetName(), CineComp.GetClass());
			FMovieScenePossessable CompPoss = MovieScene.FindPossessable(CamCompGuid);
			CompPoss.SetParent(Poss.GetGuid());
			Sequence.BindPossessableObject(CamCompGuid, CineComp, CamActor);
			break;
		}
	}
	if (CineComp != nullptr)
	{
		break;
	}
}

if (CineComp == nullptr)
{
	Throw("No bound ACineCameraActor with a UCineCameraComponent was found.");
}

int32 TicksPerFrame = 1000;
FFrameNumber PullStart(36 * TicksPerFrame);
FFrameNumber PullEnd(72 * TicksPerFrame);

// Focal length zoom track: 50mm -> 85mm
UMovieSceneFloatTrack FocalTrack = MovieScene.AddTrack<UMovieSceneFloatTrack>(CamCompGuid);
FocalTrack.SetPropertyNameAndPath(FName("CurrentFocalLength"), "CurrentFocalLength");
UMovieSceneFloatSection FocalSection = Cast<UMovieSceneFloatSection>(FocalTrack.CreateNewSection());
FocalSection.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(120 * TicksPerFrame)));
FocalTrack.AddSection(FocalSection);

FMovieSceneFloatChannel FocalChannel = FocalSection.GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
FocalChannel.AddCubicKey(PullStart, 50.0f);
FocalChannel.AddCubicKey(PullEnd, 85.0f);

// Rack focus distance track: 165cm foreground -> 540cm background
UMovieSceneFloatTrack FocusTrack = MovieScene.AddTrack<UMovieSceneFloatTrack>(CamCompGuid);
FocusTrack.SetPropertyNameAndPath(FName("ManualFocusDistance"), "FocusSettings.ManualFocusDistance");
UMovieSceneFloatSection FocusSection = Cast<UMovieSceneFloatSection>(FocusTrack.CreateNewSection());
FocusSection.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(120 * TicksPerFrame)));
FocusTrack.AddSection(FocusSection);

FMovieSceneFloatChannel FocusChannel = FocusSection.GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
FocusChannel.AddCubicKey(PullStart, 165.0f);
FocusChannel.AddCubicKey(PullEnd, 540.0f);

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetStringField("cameraComponent", CineComp.GetName());
Report.SetNumberField("startFocalLengthMm", 50.0);
Report.SetNumberField("endFocalLengthMm", 85.0);
Report.SetNumberField("startFocusDistanceCm", 165.0);
Report.SetNumberField("endFocusDistanceCm", 540.0);

UE_LOGFMT(LogAngelscript, Log, "Animated focal length (50mm->85mm) and rack-focus pull (165cm->540cm) on {}.", CineComp.GetName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
