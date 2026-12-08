/**
 * @version v1
 * @summary Audits AI squad suppression meters and morale states for clamped-stuck values or fleeing units running aggressive combat tasks.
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
 * check-ai-squad-suppression-morale
 */
/**
 * @begin check-ai-squad-suppression-morale
 * @summary Compares live squad morale and per-agent suppression ratios against active BehaviorTree/StateTree combat stances to detect contradictory tactical states.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI squad suppression and morale audit.");
}

TArray<FAISquadMoraleSnapshot> Agents;
AISquadDebug::GetSquadSuppressionAndMoraleStates(World, Agents);

FJsonArray Contradictions;
int32 SuppressedCount = 0;
int32 FleeingCount = 0;

for (int32 i = 0; i < Agents.Num(); ++i)
{
	FAISquadMoraleSnapshot Agent = Agents[i];
	if (Agent.SuppressionRatio >= 0.8f)
	{
		SuppressedCount += 1;
	}
	if (Agent.MoraleStateName == "Fleeing" || Agent.MoraleStateName == "Broken")
	{
		FleeingCount += 1;
	}

	bool bOutOfBoundsRatio = (!FMath::IsFinite(Agent.SuppressionRatio) || Agent.SuppressionRatio < 0.0f || Agent.SuppressionRatio > 1.01f);
	bool bFleeingWhileCharging = ((Agent.MoraleStateName == "Fleeing" || Agent.MoraleStateName == "Broken") && Agent.bIsExecutingAggressiveAttackTask);
	bool bPinnedWithoutCoverOrDecay = (Agent.SuppressionRatio >= 0.99f && Agent.TimeSinceLastIncomingFireSec > 12.0f);

	if (bOutOfBoundsRatio || bFleeingWhileCharging || bPinnedWithoutCoverOrDecay)
	{
		FJsonObject Entry;
		Entry.SetStringField("squad", Agent.SquadId);
		Entry.SetStringField("agent", Agent.AgentLabel);
		Entry.SetStringField("moraleState", Agent.MoraleStateName);
		Entry.SetNumberField("suppressionRatio", Agent.SuppressionRatio);
		Entry.SetNumberField("timeSinceFireSec", Agent.TimeSinceLastIncomingFireSec);
		Entry.SetBoolField("outOfBoundsRatio", bOutOfBoundsRatio);
		Entry.SetBoolField("fleeingWhileCharging", bFleeingWhileCharging);
		Entry.SetBoolField("stuckPinned", bPinnedWithoutCoverOrDecay);
		Contradictions.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("agentsAudited", Agents.Num());
Report.SetNumberField("suppressedAgents", SuppressedCount);
Report.SetNumberField("fleeingAgents", FleeingCount);
Report.SetNumberField("contradictionCount", Contradictions.Num());
Report.SetArrayField("contradictions", Contradictions);

if (Contradictions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI suppression/morale audit detected {} tactical state contradictions across {} squad agents.", Contradictions.Num(), Agents.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI suppression/morale audit passed across {} squad agents.", Agents.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
