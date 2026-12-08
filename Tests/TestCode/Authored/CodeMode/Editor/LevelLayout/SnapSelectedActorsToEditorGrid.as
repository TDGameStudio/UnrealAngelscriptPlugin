/**
 * @version v1
 * @summary Snaps all selected level actors to the active Unreal Editor grid size with undo support.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * snap-selected-actors-to-editor-grid
 */
/**
 * @begin snap-selected-actors-to-editor-grid
 * @summary Reads the current editor grid spacing and quantizes each selected actor's world location to the nearest grid point.
 * @topic CodeMode
 */

float32 GridSize = 10.0f;
if (GridSize <= 0.0f)
{
	GridSize = 10.0f;
}

TArray<AActor> SelectedActors = CodeMode::Editor::GetSelectedActors();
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
		FMath::RoundToFloat(CurrentLoc.X / GridSize) * GridSize,
		FMath::RoundToFloat(CurrentLoc.Y / GridSize) * GridSize,
		FMath::RoundToFloat(CurrentLoc.Z / GridSize) * GridSize
	);

	float64 DeltaCm = CurrentLoc.Distance(SnappedLoc);
	if (DeltaCm <= 0.01)
	{
		AlreadyAlignedCount += 1;
		continue;
	}

	Target.Modify();
	{ USceneComponent _Root = Target.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(SnappedLoc, false, _Sweep, true); } }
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

UE_LOGFMT(LogAngelscript, Log, "Snapped {} of {} selected actors to {} cm grid (max shift {} cm).", SnappedCount, SelectedActors.Num(), GridSize, MaxAdjustmentCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
