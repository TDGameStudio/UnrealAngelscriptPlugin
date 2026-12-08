/**
 * @version v1
 * @summary Detects stale, empty, or orphaned AWorldPartitionHLOD proxy actors whose source cells changed or whose HLOD layer was deleted.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * detect-stale-or-orphaned-hlod-proxy-actors
 */
/**
 * @begin detect-stale-or-orphaned-hlod-proxy-actors
 * @summary Inspects AWorldPartitionHLOD actors for outdated source hashes, zero source actor counts, or invalid HLODLayer references.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for stale HLOD proxy actor audit.");
}

TArray<AWorldPartitionHLOD> HlodActors;
GetAllActorsOfClass(HlodActors);

int32 StaleCount = 0;
int32 EmptyCount = 0;
int32 OrphanedLayerCount = 0;
FJsonArray ProblematicHlodActors;

for (int32 Index = 0; Index < HlodActors.Num(); ++Index)
{
	AWorldPartitionHLOD HlodActor = HlodActors[Index];
	if (HlodActor == nullptr)
	{
		continue;
	}

	uint32 StoredHash = HlodActor.GetHLODHash();
	uint32 ComputedHash = HlodActor.ComputeHLODHash();
	bool bIsStale = (StoredHash == 0) || (StoredHash != ComputedHash);
	bool bIsEmpty = HlodActor.GetSourceActors() == nullptr || HlodActor.GetSourceActors().IsEmpty();
	bool bOrphanedLayer = HlodActor.GetSourceCellName() == NAME_None;

	if (bIsStale)
	{
		StaleCount += 1;
	}
	if (bIsEmpty)
	{
		EmptyCount += 1;
	}
	if (bOrphanedLayer)
	{
		OrphanedLayerCount += 1;
	}

	if (bIsStale || bIsEmpty || bOrphanedLayer)
	{
		FJsonObject Entry;
		Entry.SetStringField("hlodLabel", HlodActor.GetActorNameOrLabel());
		Entry.SetStringField("sourceCellName", FString::Format("{}", HlodActor.GetSourceCellName()));
		Entry.SetNumberField("lodLevel", HlodActor.GetLODLevel());
		Entry.SetBoolField("isStaleHash", bIsStale);
		Entry.SetBoolField("isEmptySourceActors", bIsEmpty);
		Entry.SetBoolField("orphanedSourceCell", bOrphanedLayer);
		ProblematicHlodActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalHLODActors", HlodActors.Num());
Report.SetNumberField("staleCount", StaleCount);
Report.SetNumberField("emptyCount", EmptyCount);
Report.SetNumberField("orphanedCount", OrphanedLayerCount);
Report.SetArrayField("problematicHlodActors", ProblematicHlodActors);

if (ProblematicHlodActors.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} stale, empty, or orphaned AWorldPartitionHLOD proxy actors.", ProblematicHlodActors.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} AWorldPartitionHLOD proxy actors are fresh and valid.", HlodActors.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
