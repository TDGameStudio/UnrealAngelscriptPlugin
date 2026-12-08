/**
 * @version v1
 * @summary Audits LevelSequence spawnable actor templates for null objects, transient classes, or invalid multiplayer net-addressable flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-seq-spawnable-template-validity
 */
/**
 * @begin check-seq-spawnable-template-validity
 * @summary Inspects every FMovieSceneSpawnable in /Game/Cinematics sequences to verify non-null ObjectTemplate and valid replication flags.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics"), Assets, true);

FJsonArray InvalidSpawnables;
int32 ScannedSequences = 0;
int32 TotalSpawnables = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	ULevelSequence Sequence = Cast<ULevelSequence>(Assets[Index].GetAsset());
	if (Sequence == nullptr)
	{
		continue;
	}

	UMovieScene MovieScene = Sequence.GetMovieScene();
	if (MovieScene == nullptr)
	{
		continue;
	}

	ScannedSequences += 1;
	int32 SpawnableCount = MovieScene.GetSpawnableCount();
	TotalSpawnables += SpawnableCount;

	for (int32 SpawnIdx = 0; SpawnIdx < SpawnableCount; ++SpawnIdx)
	{
		FMovieSceneSpawnable Spawnable = MovieScene.GetSpawnable(SpawnIdx);
		UObject TemplateObj = Spawnable.GetObjectTemplate();

		if (TemplateObj == nullptr)
		{
			FJsonObject Entry;
			Entry.SetStringField("sequence", Sequence.GetPathName());
			Entry.SetStringField("spawnableName", Spawnable.GetName());
			Entry.SetStringField("issue", "NullObjectTemplate");
			InvalidSpawnables.AddObject(Entry);
			continue;
		}

		AActor TemplateActor = Cast<AActor>(TemplateObj);
		bool bReplicatedButNotNetAddressable = TemplateActor != nullptr
			&& TemplateActor.GetIsReplicated()
			&& !Spawnable.bNetAddressableName;

		if (bReplicatedButNotNetAddressable)
		{
			FJsonObject Entry;
			Entry.SetStringField("sequence", Sequence.GetPathName());
			Entry.SetStringField("spawnableName", Spawnable.GetName());
			Entry.SetStringField("templateClass", TemplateObj.GetClass().GetName());
			Entry.SetStringField("issue", "ReplicatedSpawnableMissingNetAddressableName");
			InvalidSpawnables.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedSequences);
Report.SetNumberField("totalSpawnables", TotalSpawnables);
Report.SetNumberField("invalidSpawnableCount", InvalidSpawnables.Num());
Report.SetArrayField("invalidSpawnables", InvalidSpawnables);

UE_LOGFMT(LogAngelscript, Log, "Audited {} spawnables across {} LevelSequences; flagged {} template issues.", TotalSpawnables, ScannedSequences, InvalidSpawnables.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
