/**
 * @version v1
 * @summary Snaps off-grid reflection capture actor heights to a uniform vertical grid increment with undoable transactions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * snap-reflection-captures-to-grid-height
 */
/**
 * @begin snap-reflection-captures-to-grid-height
 * @summary Rounds reflection capture Z coordinates to the nearest 50 cm grid step using Modify() for clean cubemap alignment.
 * @topic CodeMode
 */
const float GridSnapCm = 50.0f;

TArray<AReflectionCapture> Captures;
GetAllActorsOfClass(Captures);

FJsonArray Snapped;
for (int32 Idx = 0; Idx < Captures.Num(); ++Idx)
{
	AReflectionCapture Capture = Captures[Idx];
	if (Capture == nullptr)
	{
		continue;
	}

	USceneComponent RootComp = Capture.GetRootComponent();
	if (RootComp == nullptr)
	{
		continue;
	}

	FVector OldLoc = Capture.GetActorLocation();
	float SnappedZ = float(int32((OldLoc.Z + (GridSnapCm * 0.5f)) / GridSnapCm)) * GridSnapCm;
	if (FMath::Abs(SnappedZ - OldLoc.Z) > 0.1f)
	{
		FVector NewLoc(OldLoc.X, OldLoc.Y, SnappedZ);
		CodeMode::Editor::Modify(RootComp);
		FHitResult SweepHit;
		RootComp.SetWorldLocation(NewLoc, false, SweepHit, false);

		FJsonObject Entry;
		Entry.SetStringField("actor", Capture.GetActorNameOrLabel());
		Entry.SetNumberField("oldZ", OldLoc.Z);
		Entry.SetNumberField("newZ", SnappedZ);
		Snapped.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("captureCount", Captures.Num());
Report.SetNumberField("snappedCount", Snapped.Num());
Report.SetArrayField("snapped", Snapped);

UE_LOGFMT(LogAngelscript, Log, "Snapped {} of {} reflection captures to {} cm height grid.", Snapped.Num(), Captures.Num(), GridSnapCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
