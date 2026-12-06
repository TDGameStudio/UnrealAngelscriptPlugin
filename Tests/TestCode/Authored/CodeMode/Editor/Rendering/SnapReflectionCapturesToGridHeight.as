/**
 * @version v1
 * @summary Snaps off-grid reflection capture actor heights to a uniform vertical grid increment with undoable transactions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * snap-reflection-captures-to-grid-height
 */
/**
 * @begin snap-reflection-captures-to-grid-height
 * @summary Rounds reflection capture Z coordinates to the nearest 50 cm grid step using Modify() for clean cubemap alignment.
 * @topic CodeMode
 */
const float VerticalGridCm = 50.0;
const float EpsilonCm = 0.5;

TArray<AReflectionCapture> Captures;
GetAllActorsOfClass(Captures);

int32 SnappedCount = 0;
FJsonArray MovedCaptures;

for (int32 Index = 0; Index < Captures.Num(); ++Index)
{
	AReflectionCapture Capture = Captures[Index];
	if (Capture == nullptr)
	{
		continue;
	}

	FVector Loc = Capture.GetActorLocation();
	float SnappedZ = Math::RoundToFloat(Loc.Z / VerticalGridCm) * VerticalGridCm;
	float DeltaZ = Math::Abs(SnappedZ - Loc.Z);
	if (DeltaZ < EpsilonCm)
	{
		continue;
	}

	Capture.Modify();
	FVector NewLoc(Loc.X, Loc.Y, SnappedZ);
	Capture.SetActorLocation(NewLoc);
	SnappedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Capture.GetActorNameOrLabel());
	Entry.SetNumberField("oldZ", Loc.Z);
	Entry.SetNumberField("newZ", SnappedZ);
	MovedCaptures.AddObject(Entry);
}

Log(f"Snapped {SnappedCount} of {Captures.Num()} reflection captures to {VerticalGridCm} cm vertical grid.");

FJsonObject Report;
Report.SetNumberField("totalCaptures", Captures.Num());
Report.SetNumberField("snappedCount", SnappedCount);
Report.SetNumberField("gridStepCm", VerticalGridCm);
Report.SetArrayField("movedCaptures", MovedCaptures);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
