/**
 * @version v1
 * @summary Batch-repacks dirty or out-of-date APackedLevelActor blueprints in the active world and records ISM instance count deltas.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * batch-repack-dirty-packed-level-actors
 */
/**
 * @begin batch-repack-dirty-packed-level-actors
 * @summary Iterates unique out-of-date APackedLevelActor classes, triggers UPackedLevelActorBuilder::UpdateBlueprint, and reports before/after instance totals.
 * @topic CodeMode
 */
TArray<APackedLevelActor> PackedActors;
GetAllActorsOfClass(PackedActors);

TMap<FString, bool> ProcessedClasses;
int32 RepackedCount = 0;
int32 FailedRepacks = 0;
FJsonArray RepackEntries;

for (int32 Index = 0; Index < PackedActors.Num(); ++Index)
{
	APackedLevelActor Pack = PackedActors[Index];
	if (Pack == nullptr)
	{
		continue;
	}

	FString ClassPath = Pack.GetClass().GetPathName();
	bool bSeen = false;
	if (ProcessedClasses.Find(ClassPath, bSeen))
	{
		continue;
	}
	ProcessedClasses.Add(ClassPath, true);

	if (!FPackedLevelActorUtils::IsPackedLevelActorOutOfDate(Pack))
	{
		continue;
	}

	TArray<UInstancedStaticMeshComponent> PreIsms;
	Pack.GetComponentsByClass(PreIsms);
	int32 PreInstances = 0;
	for (int32 PreIdx = 0; PreIdx < PreIsms.Num(); ++PreIdx)
	{
		PreInstances += PreIsms[PreIdx].GetInstanceCount();
	}

	bool bSuccess = FPackedLevelActorUtils::UpdateBlueprint(Pack, false);
	if (!bSuccess)
	{
		FailedRepacks += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Failed to repack PackedLevelActor blueprint {}.", ClassPath);
		continue;
	}

	TArray<UInstancedStaticMeshComponent> PostIsms;
	Pack.GetComponentsByClass(PostIsms);
	int32 PostInstances = 0;
	for (int32 PostIdx = 0; PostIdx < PostIsms.Num(); ++PostIdx)
	{
		PostInstances += PostIsms[PostIdx].GetInstanceCount();
	}

	RepackedCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("blueprintClassPath", ClassPath);
	Entry.SetNumberField("preIsmComponents", PreIsms.Num());
	Entry.SetNumberField("postIsmComponents", PostIsms.Num());
	Entry.SetNumberField("preInstances", PreInstances);
	Entry.SetNumberField("postInstances", PostInstances);
	Entry.SetNumberField("instanceDelta", PostInstances - PreInstances);
	RepackEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedPackedActors", PackedActors.Num());
Report.SetNumberField("repackedBlueprintCount", RepackedCount);
Report.SetNumberField("failedRepackCount", FailedRepacks);
Report.SetArrayField("repackedBlueprints", RepackEntries);

UE_LOGFMT(LogAngelscript, Log, "Batch-repacked {} stale PackedLevelActor blueprints ({} failures).", RepackedCount, FailedRepacks);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
