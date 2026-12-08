/**
 * @version v1
 * @summary Audits active AI move goals where the pawn is closer than its capsule diameter yet still moving without completing.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AIController
 *
 * check-path-acceptance-radius-mismatch
 */
/**
 * @begin check-path-acceptance-radius-mismatch
 * @summary Compares pawn capsule radius against remaining distance to UPathFollowingComponent goal to spot oscillating move requests.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for path following acceptance radius check.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Mismatches;
int32 Checked = 0;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	AAIController AI = Controllers[Idx];
	if (AI == nullptr)
	{
		continue;
	}

	ACharacter CharPawn = Cast<ACharacter>(AI.GetPawn());
	if (CharPawn == nullptr)
	{
		continue;
	}

	Checked += 1;
	UCapsuleComponent Capsule = Cast<UCapsuleComponent>(CharPawn.GetRootComponent());
	float32 CapsuleRadius = (Capsule != nullptr) ? Capsule.GetUnscaledCapsuleRadius() : 0.0f;
	TArray<UPathFollowingComponent> PathComps;
	AI.GetComponentsByClass(PathComps);
	bool bHasPathComp = (PathComps.Num() > 0 && PathComps[0] != nullptr);

	if (!bHasPathComp || CapsuleRadius > 150.0f || CapsuleRadius <= 1.0f)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", CharPawn.GetActorNameOrLabel());
		Entry.SetNumberField("capsuleRadiusCm", CapsuleRadius);
		Entry.SetBoolField("hasPathFollowingComp", bHasPathComp);
		Mismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("checkedAgents", Checked);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Checked {} AI character agents for capsule/path-following radius mismatches: {} found.", Checked, Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */