/**
 * @version v1
 * @summary Compares actor RuntimeGrid streaming ranges against assigned UHLODLayer loading ranges to catch popping gaps on cell unload.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-hlod-streaming-grid-mismatch
 */
/**
 * @begin check-hlod-streaming-grid-mismatch
 * @summary Inspects FWorldPartitionActorDesc RuntimeGrid assignments versus UHLODLayer loading ranges to flag premature cell unload gaps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for HLOD streaming grid mismatch audit.");
}

UWorldPartition WorldPartition = World.GetWorldPartition();
if (WorldPartition == nullptr)
{
	Throw("Active world does not have World Partition enabled.");
}

TMap<FName, float64> GridLoadingRange;
TArray<FSpatialHashRuntimeGrid> Grids;
WorldPartition.GetRuntimeGrids(Grids);
for (int32 GridIdx = 0; GridIdx < Grids.Num(); ++GridIdx)
{
	GridLoadingRange.Add(Grids[GridIdx].GridName, Grids[GridIdx].LoadingRange);
}

TArray<FWorldPartitionActorDesc> ActorDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);

int32 DescsChecked = 0;
FJsonArray GridMismatches;

for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FWorldPartitionActorDesc Desc = ActorDescs[Index];
	if (!Desc.bIsSpatiallyLoaded || !Desc.HLODLayer.IsValid())
	{
		continue;
	}

	UHLODLayer HlodLayer = Cast<UHLODLayer>(Desc.HLODLayer.TryLoad());
	if (HlodLayer == nullptr || !HlodLayer.IsSpatiallyLoaded())
	{
		continue;
	}

	DescsChecked += 1;
	float64 ActorGridRange = 0.0;
	bool bHasGrid = GridLoadingRange.Find(Desc.RuntimeGrid, ActorGridRange);

	if (!bHasGrid || HlodLayer.GetLoadingRange() <= ActorGridRange)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", FString::Format("{}", Desc.ActorLabel));
		Entry.SetStringField("runtimeGrid", FString::Format("{}", Desc.RuntimeGrid));
		Entry.SetNumberField("gridLoadingRange", ActorGridRange);
		Entry.SetStringField("hlodLayer", HlodLayer.GetName());
		Entry.SetNumberField("hlodLoadingRange", HlodLayer.GetLoadingRange());
		Entry.SetBoolField("unknownRuntimeGrid", !bHasGrid);
		GridMismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("descsChecked", DescsChecked);
Report.SetNumberField("mismatchCount", GridMismatches.Num());
Report.SetArrayField("gridMismatches", GridMismatches);

if (GridMismatches.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} actors whose HLOD loading range does not exceed their RuntimeGrid loading range.", GridMismatches.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified HLOD-to-RuntimeGrid range alignment across {} spatially loaded actors.", DescsChecked);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
