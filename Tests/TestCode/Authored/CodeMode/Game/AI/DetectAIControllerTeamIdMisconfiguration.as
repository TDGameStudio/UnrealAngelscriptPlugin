/**
 * @version v1
 * @summary Audits GenericTeamId assignments across all AIControllers via Clang C++ interface bindings to catch unassigned NoTeam bots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-ai-controller-team-id-misconfiguration
 */
/**
 * @begin detect-ai-controller-team-id-misconfiguration
 * @summary Queries IGenericTeamAgentInterface::GetGenericTeamId on every AAIController to report team distribution and NoTeam (255) leaks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AIController team ID audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

TMap<int32, int32> TeamHistogram;
FJsonArray UnassignedTeamAgents;
int32 NoTeamId = 255;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	int32 TeamId = AIDebug::GetGenericTeamId(AI);
	int32 CurrentCount = 0;
	TeamHistogram.Find(TeamId, CurrentCount);
	TeamHistogram.Add(TeamId, CurrentCount + 1);

	if (TeamId == NoTeamId)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("class", AI.GetClass().GetName());
		Entry.SetStringField("pawn", AI.GetPawn() != nullptr ? AI.GetPawn().GetActorNameOrLabel() : "None");
		UnassignedTeamAgents.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "AIController {} has FGenericTeamId::NoTeam (255).", AI.GetActorNameOrLabel());
	}
}

FJsonObject TeamCountsJson;
for (auto& __Pair : TeamHistogram)
{
	auto TeamKey = __Pair.Key;
	auto MemberCount = __Pair.Value;
	TeamCountsJson.SetNumberField(FString::Format("team_{}", TeamKey), MemberCount);
}

FJsonObject Report;
Report.SetNumberField("totalControllers", Controllers.Num());
Report.SetNumberField("noTeamCount", UnassignedTeamAgents.Num());
Report.SetObjectField("teamDistribution", TeamCountsJson);
Report.SetArrayField("unassignedAgents", UnassignedTeamAgents);

UE_LOGFMT(LogAngelscript, Log, "AI TeamId audit: {} controllers stuck at NoTeam (255) out of {}.", UnassignedTeamAgents.Num(), Controllers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
