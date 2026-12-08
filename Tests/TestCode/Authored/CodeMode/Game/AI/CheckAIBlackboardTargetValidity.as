/**
 * @version v1
 * @summary Audits active UBlackboardComponent target keys across AI controllers for destroyed actors, zero-vector fallbacks, or extreme ranges.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AI
 * @topic Cap:RuntimeDeepDebug
 *
 * check-ai-blackboard-target-validity
 */
/**
 * @begin check-ai-blackboard-target-validity
 * @summary Inspects Blackboard TargetActor, MoveToLocation, and LastKnownTargetLocation keys on all AAIController instances to catch stale combat state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI Blackboard target validity audit.");
}

const float32 MaxReasonableTargetDistCm = 25000.0f;

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

int32 AuditedBlackboards = 0;
FJsonArray Anomalies;

for (int32 i = 0; i < Controllers.Num(); ++i)
{
	AAIController AI = Controllers[i];
	if (AI == nullptr)
	{
		continue;
	}

	UBlackboardComponent BB = AI.GetBlackboardComponent();
	if (BB == nullptr)
	{
		continue;
	}

	AuditedBlackboards += 1;
	FAIBlackboardTargetSnapshot Snap = BTDebug::InspectTargetKeys(BB);
	APawn ControlledPawn = AI.GetControlledPawn();

	bool bTargetPendingKill = (Snap.bHasTargetActorKey && !Snap.bTargetActorValid);
	bool bMoveLocZeroOrigin = (Snap.bHasMoveLocationKey && Snap.MoveLocation.SizeSquared() < 1.0f);
	bool bMoveLocNonFinite = (Snap.bHasMoveLocationKey && !FMath::IsFinite(Snap.MoveLocation.X + Snap.MoveLocation.Y + Snap.MoveLocation.Z));
	bool bTargetTooFar = false;
	float32 TargetDistCm = 0.0f;

	if (ControlledPawn != nullptr && Snap.bTargetActorValid)
	{
		TargetDistCm = ControlledPawn.GetActorLocation().Distance(Snap.TargetActorLocation);
		bTargetTooFar = (TargetDistCm > MaxReasonableTargetDistCm);
	}

	if (bTargetPendingKill || bMoveLocZeroOrigin || bMoveLocNonFinite || bTargetTooFar)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", (ControlledPawn != nullptr) ? ControlledPawn.GetActorNameOrLabel() : "<None>");
		Entry.SetBoolField("targetPendingKill", bTargetPendingKill);
		Entry.SetBoolField("moveLocationZeroOrigin", bMoveLocZeroOrigin);
		Entry.SetBoolField("moveLocationNonFinite", bMoveLocNonFinite);
		Entry.SetBoolField("targetTooFar", bTargetTooFar);
		Entry.SetNumberField("targetDistanceCm", TargetDistCm);
		Anomalies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedBlackboards", AuditedBlackboards);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI Blackboard target audit flagged {} stale or invalid target keys across {} controllers.", Anomalies.Num(), AuditedBlackboards);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI Blackboard target audit passed across {} active blackboards.", AuditedBlackboards);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
