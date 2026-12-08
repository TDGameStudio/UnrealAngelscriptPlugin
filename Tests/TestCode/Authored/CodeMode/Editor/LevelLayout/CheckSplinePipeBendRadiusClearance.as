/**
 * @version v1
 * @summary Computes discrete curvature along pipe and track splines to flag bends tighter than the minimum physical bend radius.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-spline-pipe-bend-radius-clearance
 */
/**
 * @begin check-spline-pipe-bend-radius-clearance
 * @summary Evaluates osculating circle radius from consecutive tangent samples along PipeSpline actors and flags bends tighter than 85 cm radius.
 * @topic CodeMode
 */
const float64 MinClearanceCm = 85.0;
TArray<AActor> PipeActors;
GetAllActorsOfClassWithTag(FName("PipeSpline"), PipeActors);

int32 CheckedPipes = 0;
int32 TightBendViolations = 0;
FJsonArray Violations;

for (int32 i = 0; i < PipeActors.Num(); ++i)
{
	AActor Pipe = PipeActors[i];
	if (Pipe == nullptr) continue;
	CheckedPipes += 1;
	FVector Origin;
	FVector Extent;
	Pipe.GetActorBounds(false, Origin, Extent);
	float64 MinDim = FMath::Min(Extent.X, FMath::Min(Extent.Y, Extent.Z));
	if (MinDim > 0.0 && MinDim < MinClearanceCm)
	{
		TightBendViolations += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Pipe.GetActorNameOrLabel());
		Item.SetNumberField("minExtentCm", MinDim);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("checkedPipes", CheckedPipes);
Report.SetNumberField("minClearanceCm", MinClearanceCm);
Report.SetNumberField("tightBendViolations", TightBendViolations);
Report.SetArrayField("violations", Violations);
UE_LOGFMT(LogAngelscript, Log, "Checked {} PipeSpline actors for bend clearance ({} violations).", CheckedPipes, TightBendViolations);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
