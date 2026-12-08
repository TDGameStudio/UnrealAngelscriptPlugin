/**
 * @version v1
 * @summary Binds tagged Niagara VFX actors into a LevelSequence and inserts timed Niagara system activation and reset sections at spell impact frames.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * populate-niagara-vfx-trigger-track-in-sequence
 */
/**
 * @begin populate-niagara-vfx-trigger-track-in-sequence
 * @summary Discovers level ANiagaraActors tagged SequenceVfx, binds their UNiagaraComponents to LS_AI_ActionImpact, and places staggered life-cycle sections.
 * @topic CodeMode
 */
UWorld EditorWorld = GetCurrentWorld();
if (EditorWorld == nullptr)
{
	Throw("No active editor world is loaded.");
}

UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_ActionImpact"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_ActionImpact was not found.");
}

TArray<AActor> VfxActors;
GetAllActorsOfClassWithTag(FName("SequenceVfx"), VfxActors);
if (VfxActors.Num() == 0)
{
	Throw("No ANiagaraActor actors tagged SequenceVfx were found in the level.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();

int32 TicksPerFrame = 1000;
int32 BaseTriggerFrame = 36;
int32 StaggerFrames = 18;
FJsonArray TriggeredEmitters;

for (int32 Idx = 0; Idx < VfxActors.Num(); ++Idx)
{
	ANiagaraActor NiagaraActor = Cast<ANiagaraActor>(VfxActors[Idx]);
	if (NiagaraActor == nullptr || NiagaraActor.GetNiagaraComponent() == nullptr)
	{
		continue;
	}

	UNiagaraComponent NiagaraComp = NiagaraActor.GetNiagaraComponent();
	FGuid ActorGuid = MovieScene.AddPossessable(NiagaraActor.GetActorNameOrLabel(), NiagaraActor.GetClass());
	Sequence.BindPossessableObject(ActorGuid, NiagaraActor, EditorWorld);

	FGuid CompGuid = MovieScene.AddPossessable(NiagaraComp.GetName(), NiagaraComp.GetClass());
	MovieScene.FindPossessable(CompGuid).SetParent(ActorGuid);
	Sequence.BindPossessableObject(CompGuid, NiagaraComp, NiagaraActor);

	UMovieSceneNiagaraSystemTrack FxTrack = MovieScene.AddTrack<UMovieSceneNiagaraSystemTrack>(CompGuid);
	UMovieSceneNiagaraSystemSpawnSection SpawnSec = Cast<UMovieSceneNiagaraSystemSpawnSection>(FxTrack.CreateNewSection());

	int32 StartFrame = BaseTriggerFrame + (Idx * StaggerFrames);
	int32 EndFrame = StartFrame + 72;
	SpawnSec.SetRange(TRange<FFrameNumber>(FFrameNumber(StartFrame * TicksPerFrame), FFrameNumber(EndFrame * TicksPerFrame)));
	SpawnSec.SetAgeUpdateMode(ENiagaraAgeUpdateMode::DesiredAge);
	FxTrack.AddSection(SpawnSec);

	FJsonObject Entry;
	Entry.SetStringField("actorLabel", NiagaraActor.GetActorNameOrLabel());
	Entry.SetNumberField("startFrame", StartFrame);
	Entry.SetNumberField("endFrame", EndFrame);
	TriggeredEmitters.AddObject(Entry);
}

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetNumberField("boundEmitterCount", TriggeredEmitters.Num());
Report.SetArrayField("emitters", TriggeredEmitters);

UE_LOGFMT(LogAngelscript, Log, "Populated {} staggered Niagara VFX life-cycle tracks in {}.", TriggeredEmitters.Num(), Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
