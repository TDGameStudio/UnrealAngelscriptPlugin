/**
 * @version v1
 * @summary Converts selected editor actors into self-contained LevelSequence spawnable templates and attaches visibility tracks to toggle props on cue.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * configure-spawnable-hero-and-prop-templates-in-sequence
 */
/**
 * @begin configure-spawnable-hero-and-prop-templates-in-sequence
 * @summary Creates LS_AI_PortableCutscene, clones selected level actors into MovieScene spawnable templates, and keys bHidden visibility switches.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSub = UEditorActorSubsystem::Get();
TArray<AActor> SelectedActors = ActorSub.GetSelectedLevelActors();
if (SelectedActors.Num() == 0)
{
	Throw("Select at least one hero or prop actor in the viewport to convert into a LevelSequence spawnable.");
}

ULevelSequenceFactoryNew Factory = NewObject<ULevelSequenceFactoryNew>();
ULevelSequence Sequence = Cast<ULevelSequence>(
	UAssetToolsStatics::CreateAsset("LS_AI_PortableCutscene", "/Game/Cinematics/Generated", ULevelSequence::StaticClass(), Factory)
);
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("Failed to create LS_AI_PortableCutscene.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.SetDisplayRate(FFrameRate(24, 1));
MovieScene.SetTickResolutionDirectly(FFrameRate(24000, 1));
int32 TicksPerFrame = 1000;
MovieScene.SetPlaybackRange(FFrameNumber(0), 180 * TicksPerFrame);

FJsonArray SpawnablesJson;
for (int32 Idx = 0; Idx < SelectedActors.Num(); ++Idx)
{
	AActor SourceActor = SelectedActors[Idx];
	if (SourceActor == nullptr)
	{
		continue;
	}

	FGuid SpawnGuid = Sequence.MakeSpawnableTemplateFromInstance(SourceActor, FName(SourceActor.GetActorNameOrLabel()));
	if (!SpawnGuid.IsValid())
	{
		UE_LOGFMT(LogAngelscript, Warning, "Could not create spawnable template for {}.", SourceActor.GetActorNameOrLabel());
		continue;
	}

	// Add actor visibility track so props can appear mid-shot
	UMovieSceneVisibilityTrack VisTrack = MovieScene.AddTrack<UMovieSceneVisibilityTrack>(SpawnGuid);
	VisTrack.SetPropertyNameAndPath(FName("bHidden"), "bHidden");
	UMovieSceneBoolSection VisSec = Cast<UMovieSceneBoolSection>(VisTrack.CreateNewSection());
	VisSec.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(180 * TicksPerFrame)));
	VisTrack.AddSection(VisSec);

	FMovieSceneBoolChannel VisChannel = VisSec.GetChannelProxy().GetChannel<FMovieSceneBoolChannel>(0);
	VisChannel.GetData().AddKey(FFrameNumber(0), false);
	VisChannel.GetData().AddKey(FFrameNumber(156 * TicksPerFrame), true);

	FJsonObject Entry;
	Entry.SetStringField("templateName", SourceActor.GetActorNameOrLabel());
	Entry.SetStringField("spawnableGuid", SpawnGuid.ToString());
	Entry.SetStringField("actorClass", SourceActor.GetClass().GetName());
	SpawnablesJson.AddObject(Entry);
}

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetNumberField("spawnableCount", SpawnablesJson.Num());
Report.SetArrayField("spawnables", SpawnablesJson);

UE_LOGFMT(LogAngelscript, Log, "Configured {} self-contained spawnable templates with visibility tracks in {}.", SpawnablesJson.Num(), Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
