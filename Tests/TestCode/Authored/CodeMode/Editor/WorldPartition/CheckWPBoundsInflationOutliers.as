/**
 * @version v1
 * @summary Detects spatially loaded World Partition actors whose inflated runtime bounding boxes span too many streaming cells.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-wp-bounds-inflation-outliers
 */
/**
 * @begin check-wp-bounds-inflation-outliers
 * @summary Computes how many 128m spatial cells each FWorldPartitionActorDesc bounding box overlaps and flags outliers spanning more than four cells.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition bounds inflation audit.");
}

const float64 ReferenceCellSizeCm = 12800.0;
const int32 MaxAllowedCellFootprint = 4;

TArray<FWorldPartitionActorDesc> ActorDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);

int32 SpatialActorsInspected = 0;
int32 LargestCellFootprint = 0;
FJsonArray BoundsOutliers;

for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FWorldPartitionActorDesc Desc = ActorDescs[Index];
	if (!Desc.bIsSpatiallyLoaded)
	{
		continue;
	}

	SpatialActorsInspected += 1;
	FBox Bounds = Desc.Bounds;
	int32 MinCellX = FMath::FloorToInt(Bounds.Min.X / ReferenceCellSizeCm);
	int32 MaxCellX = FMath::FloorToInt(Bounds.Max.X / ReferenceCellSizeCm);
	int32 MinCellY = FMath::FloorToInt(Bounds.Min.Y / ReferenceCellSizeCm);
	int32 MaxCellY = FMath::FloorToInt(Bounds.Max.Y / ReferenceCellSizeCm);

	int32 SpanX = FMath::Max(1, MaxCellX - MinCellX + 1);
	int32 SpanY = FMath::Max(1, MaxCellY - MinCellY + 1);
	int32 CellFootprint = SpanX * SpanY;

	if (CellFootprint > LargestCellFootprint)
	{
		LargestCellFootprint = CellFootprint;
	}

	if (CellFootprint > MaxAllowedCellFootprint)
	{
		FVector Size = Bounds.GetSize();
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", FString::Format("{}", Desc.ActorLabel));
		Entry.SetStringField("nativeClass", FString::Format("{}", Desc.NativeClass));
		Entry.SetStringField("runtimeGrid", FString::Format("{}", Desc.RuntimeGrid));
		Entry.SetNumberField("cellSpanX", SpanX);
		Entry.SetNumberField("cellSpanY", SpanY);
		Entry.SetNumberField("cellFootprint", CellFootprint);
		Entry.SetNumberField("boundsSizeX", Size.X);
		Entry.SetNumberField("boundsSizeY", Size.Y);
		BoundsOutliers.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("referenceCellSizeCm", ReferenceCellSizeCm);
Report.SetNumberField("maxAllowedCellFootprint", MaxAllowedCellFootprint);
Report.SetNumberField("spatialActorsInspected", SpatialActorsInspected);
Report.SetNumberField("largestCellFootprint", LargestCellFootprint);
Report.SetNumberField("outlierCount", BoundsOutliers.Num());
Report.SetArrayField("boundsOutliers", BoundsOutliers);

if (BoundsOutliers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} World Partition actors spanning more than {} streaming cells (peak {}).", BoundsOutliers.Num(), MaxAllowedCellFootprint, LargestCellFootprint);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} spatially loaded actors; all bounds fit within {} cells.", SpatialActorsInspected, MaxAllowedCellFootprint);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
