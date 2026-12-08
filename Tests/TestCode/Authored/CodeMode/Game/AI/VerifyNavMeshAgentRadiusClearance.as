/**
 * @version v1
 * @summary Compares pawn navigation agent radius and height properties against supported NavMesh agent configurations via Clang internals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-navmesh-agent-radius-clearance
 */
/**
 * @begin verify-navmesh-agent-radius-clearance
 * @summary Inspects FNavAgentProperties on every UNavMovementComponent against UNavigationSystemV1 supported agent descriptors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for nav agent clearance audit.");
}

UNavigationSystemV1 NavSys = UNavigationSystemV1::GetCurrent(World);
if (NavSys == nullptr)
{
	Throw("UNavigationSystemV1 is unavailable in the active world.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

FJsonArray MismatchedAgents;
int32 VerifiedCount = 0;

for (int32 Index = 0; Index < Pawns.Num(); ++Index)
{
	APawn Pawn = Pawns[Index];
	if (Pawn == nullptr)
	{
		continue;
	}

	UNavMovementComponent NavMove = Cast<UNavMovementComponent>(Pawn.GetMovementComponent());
	if (NavMove == nullptr)
	{
		continue;
	}

	FNavAgentProperties AgentProps = NavDebug::GetNavAgentProperties(NavMove);
	bool bMatchedNavData = NavDebug::HasMatchingSupportedAgent(NavSys, AgentProps);
	if (!bMatchedNavData || AgentProps.AgentRadius <= 0.0f || AgentProps.AgentHeight <= 0.0f)
	{
		FJsonObject Entry;
		Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Entry.SetNumberField("agentRadius", AgentProps.AgentRadius);
		Entry.SetNumberField("agentHeight", AgentProps.AgentHeight);
		Entry.SetNumberField("stepHeight", AgentProps.AgentStepHeight);
		Entry.SetBoolField("matchedSupportedAgent", bMatchedNavData);
		MismatchedAgents.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Pawn {} FNavAgentProperties (R={}, H={}) failed nav data match.", Pawn.GetActorNameOrLabel(), AgentProps.AgentRadius, AgentProps.AgentHeight);
	}
	else
	{
		VerifiedCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("verifiedPawns", VerifiedCount);
Report.SetNumberField("mismatchedCount", MismatchedAgents.Num());
Report.SetArrayField("mismatchedAgents", MismatchedAgents);

UE_LOGFMT(LogAngelscript, Log, "NavAgent clearance audit: {} matched supported agents, {} mismatched.", VerifiedCount, MismatchedAgents.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
