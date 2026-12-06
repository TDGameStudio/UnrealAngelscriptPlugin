/**
 * @version v1
 * @summary Snaps all selected level actors to the active Unreal Editor grid size with undo support.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * snap-selected-actors-to-editor-grid
 */
/**
 * @begin snap-selected-actors-to-editor-grid
 * @summary Reads the current editor grid spacing and quantizes each selected actor's world location to the nearest grid point.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable in the current editor context.");
}

float32 GridSize = UEditorStatics::GetGridSize();
if (GridSize <= 0.0f)
{
	GridSize = 10.0f;
}

TArray<AActor> SelectedActors = ActorSubsystem.GetSelectedLevelActors();
FJsonArray SnappedEntries;
int32 SnappedCount = 0;
int32 AlreadyAlignedCount = 0;
float64 MaxAdjustmentCm = 0.0;

for (int32 Index = 0; Index < SelectedActors.Num(); ++Index)
{
	AActor Target = SelectedActors[Index];
	if (Target == nullptr)
	{
		continue;
	}

	FVector CurrentLoc = Target.GetActorLocation();
	FVector SnappedLoc(
		Math::RoundToFloat(CurrentLoc.X / GridSize) * GridSize,
		Math::RoundToFloat(CurrentLoc.Y / GridSize) * GridSize,
		Math::RoundToFloat(CurrentLoc.Z / GridSize) * GridSize
	);

	float64 DeltaCm = CurrentLoc.Distance(SnappedLoc);
	if (DeltaCm <= 0.01)
	{
		AlreadyAlignedCount += 1;
		continue;
	}

	Target.Modify();
	Target.SetActorLocation(SnappedLoc);
	SnappedCount += 1;

	if (DeltaCm > MaxAdjustmentCm)
	{
		MaxAdjustmentCm = DeltaCm;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Target.GetActorNameOrLabel());
	Entry.SetNumberField("deltaCm", DeltaCm);
	SnappedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("gridSizeCm", GridSize);
Report.SetNumberField("selectedCount", SelectedActors.Num());
Report.SetNumberField("snappedCount", SnappedCount);
Report.SetNumberField("alreadyAlignedCount", AlreadyAlignedCount);
Report.SetNumberField("maxAdjustmentCm", MaxAdjustmentCm);
Report.SetArrayField("snappedActors", SnappedEntries);

Log(f"Snapped {SnappedCount} of {SelectedActors.Num()} selected actors to {GridSize} cm grid (max shift {MaxAdjustmentCm} cm).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
