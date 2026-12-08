/**
 * @version v1
 * @summary Compensates for off-center static mesh pivots by shifting tagged props so their visual bounding-box floor sits on a target elevation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * align-pivot-offset-to-bounding-box-floor
 */
/**
 * @begin align-pivot-offset-to-bounding-box-floor
 * @summary Measures the vertical gap between each FloorSeated actor's pivot and its visual bounds bottom, then aligns the bottom to Z=0.
 * @topic CodeMode
 */
TArray<AActor> FloorActors;
GetAllActorsOfClassWithTag(FName("FloorSeated"), FloorActors);

float64 TargetFloorElevationZ = 0.0;
int32 SeatedCount = 0;
FJsonArray SeatedEntries;

for (int32 Index = 0; Index < FloorActors.Num(); ++Index)
{
	AActor Actor = FloorActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector BoundsOrigin;
	FVector BoundsExtent;
	Actor.GetActorBounds(false, BoundsOrigin, BoundsExtent);
	if (BoundsExtent.IsNearlyZero())
	{
		continue;
	}

	float64 CurrentBottomZ = BoundsOrigin.Z - BoundsExtent.Z;
	float64 RequiredShiftZ = TargetFloorElevationZ - CurrentBottomZ;
	if (FMath::Abs(RequiredShiftZ) <= 0.05)
	{
		continue;
	}

	FVector CurrentLoc = Actor.GetActorLocation();
	float64 PivotToBottomGap = CurrentLoc.Z - CurrentBottomZ;
	FVector NewLoc(CurrentLoc.X, CurrentLoc.Y, CurrentLoc.Z + RequiredShiftZ);

	Actor.Modify();
	{ USceneComponent _Root = Actor.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(NewLoc, false, _Sweep, true); } }
	SeatedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("pivotToBottomGapCm", PivotToBottomGap);
	Entry.SetNumberField("appliedShiftZ", RequiredShiftZ);
	SeatedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("targetFloorElevationZ", TargetFloorElevationZ);
Report.SetNumberField("seatedCount", SeatedCount);
Report.SetArrayField("seatedActors", SeatedEntries);

UE_LOGFMT(LogAngelscript, Log, "Seated {} actors so their visual bounding-box floors align cleanly to Z={}.", SeatedCount, TargetFloorElevationZ);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
