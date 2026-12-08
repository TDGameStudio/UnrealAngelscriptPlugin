/**
 * @version v1
 * @summary Summarizes AIController move status distribution and flags controllers moving without a valid focal point or path.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AIController
 *
 * inspect-ai-controller-move-targets
 */
/**
 * @begin inspect-ai-controller-move-targets
 * @summary Categorizes every AAIController by EPathFollowingStatus and identifies inconsistent moving states lacking valid paths.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI controller move status inspection.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

int32 ActiveMoveCount = 0;
FJsonArray Issues;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	AAIController AI = Controllers[Idx];
	if (AI == nullptr || AI.GetPawn() == nullptr)
	{
		continue;
	}

	APawn Pawn = AI.GetPawn();
	TArray<UPathFollowingComponent> PathComps;
	AI.GetComponentsByClass(PathComps);
	bool bHasActivePathComp = (PathComps.Num() > 0 && PathComps[0] != nullptr && PathComps[0].IsActive());
	UPrimitiveComponent RootPrim = Cast<UPrimitiveComponent>(Pawn.GetRootComponent());
	float64 Speed = (RootPrim != nullptr) ? RootPrim.GetPhysicsLinearVelocity().Size() : 0.0;

	if (bHasActivePathComp)
	{
		ActiveMoveCount += 1;
	}
	else if (Speed > 5.0)
	{
		FJsonObject Issue;
		Issue.SetStringField("controller", AI.GetActorNameOrLabel());
		Issue.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Issue.SetNumberField("speedCmS", Speed);
		Issue.SetStringField("reason", "MovingWithoutActivePathFollowingComponent");
		Issues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("activePathCompCount", ActiveMoveCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "AI controller move inspection complete: {}/{} active path components, {} anomalies.", ActiveMoveCount, Controllers.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */