/**
 * @version v1
 * @summary Creates a 24fps ULevelSequence asset and binds tagged Hero and MetaHuman actors plus their SkeletalMeshComponents as possessables.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * create-level-sequence-and-bind-hero-possessables
 */
/**
 * @begin create-level-sequence-and-bind-hero-possessables
 * @summary Creates LS_AI_HeroDialogueIntro at 24fps over 240 frames and registers world actors tagged CinematicHero as MovieScene possessables.
 * @topic CodeMode
 */
UWorld EditorWorld = GetCurrentWorld();
if (EditorWorld == nullptr)
{
	Throw("No active editor world is available for LevelSequence binding.");
}

FString TargetFolder = "/Game/Cinematics/Generated";
FString AssetName = "LS_AI_HeroDialogueIntro";

ULevelSequenceFactoryNew Factory = NewObject<ULevelSequenceFactoryNew>();
ULevelSequence Sequence = Cast<ULevelSequence>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, ULevelSequence::StaticClass(), Factory)
);
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw(FString::Format("Failed to create ULevelSequence {}/{}.", TargetFolder, AssetName));
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();
MovieScene.SetDisplayRate(FFrameRate(24, 1));
MovieScene.SetTickResolutionDirectly(FFrameRate(24000, 1));
MovieScene.SetPlaybackRange(FFrameNumber(0), 240 * 1000);

TArray<AActor> HeroActors;
GetAllActorsOfClassWithTag(FName("CinematicHero"), HeroActors);

FJsonArray BoundActorsJson;
int32 BoundComponentCount = 0;

for (int32 Index = 0; Index < HeroActors.Num(); ++Index)
{
	AActor Hero = HeroActors[Index];
	if (Hero == nullptr)
	{
		continue;
	}

	FGuid ActorGuid = MovieScene.AddPossessable(Hero.GetActorNameOrLabel(), Hero.GetClass());
	Sequence.BindPossessableObject(ActorGuid, Hero, EditorWorld);

	TArray<USkeletalMeshComponent> SkelComps;
	Hero.GetComponentsByClass(SkelComps);
	FJsonArray CompGuids;

	for (int32 CIdx = 0; CIdx < SkelComps.Num(); ++CIdx)
	{
		USkeletalMeshComponent SkelComp = SkelComps[CIdx];
		FGuid CompGuid = MovieScene.AddPossessable(SkelComp.GetName(), SkelComp.GetClass());
		FMovieScenePossessable CompPoss = MovieScene.FindPossessable(CompGuid);
		CompPoss.SetParent(ActorGuid);
		Sequence.BindPossessableObject(CompGuid, SkelComp, Hero);
		CompGuids.AddString(CompGuid.ToString());
		BoundComponentCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actorLabel", Hero.GetActorNameOrLabel());
	Entry.SetStringField("actorGuid", ActorGuid.ToString());
	Entry.SetArrayField("skeletalComponentGuids", CompGuids);
	BoundActorsJson.AddObject(Entry);
}

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetNumberField("displayFps", 24);
Report.SetNumberField("durationFrames", 240);
Report.SetNumberField("boundActorCount", BoundActorsJson.Num());
Report.SetNumberField("boundSkeletalComponentCount", BoundComponentCount);
Report.SetArrayField("boundActors", BoundActorsJson);

UE_LOGFMT(LogAngelscript, Log, "Created {} and bound {} hero possessables ({} skeletal components).", Sequence.GetPathName(), BoundActorsJson.Num(), BoundComponentCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
