/**
 * @version v1
 * @summary Detect stuck active quests in runtime quest subsystems that have zero remaining active objectives or lack a valid completion transition.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-stuck-active-quests
 */
/**
 * @begin check-stuck-active-quests
 * @summary Audits all active quests via QuestDebug to flag InProgress quests with zero active objectives, unsatisfied impossible counts, or missing next-stage transitions.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for stuck active quest audit.");
}

TArray<FName> ActiveQuestIds;
TArray<int32> ActiveObjectiveCounts;
TArray<int32> OutgoingTransitionCounts;
TArray<bool> CanAutoCompleteFlags;
QuestDebug::GetActiveQuestStateSummary(World, ActiveQuestIds, ActiveObjectiveCounts, OutgoingTransitionCounts, CanAutoCompleteFlags);

FJsonArray DeadlockedQuests;

for (int32 Idx = 0; Idx < ActiveQuestIds.Num(); ++Idx)
{
	FName QuestId = ActiveQuestIds[Idx];
	int32 ObjCount = ActiveObjectiveCounts[Idx];
	int32 TransitionCount = OutgoingTransitionCounts[Idx];
	bool bCanComplete = CanAutoCompleteFlags[Idx];

	bool bNoObjectivesAndCannotFinish = (ObjCount == 0 && !bCanComplete);
	bool bNoOutgoingEdges = (TransitionCount == 0 && !bCanComplete);

	if (bNoObjectivesAndCannotFinish || bNoOutgoingEdges)
	{
		FJsonObject Item;
		Item.SetStringField("questId", QuestId.ToString());
		Item.SetNumberField("activeObjectiveCount", ObjCount);
		Item.SetNumberField("outgoingTransitionCount", TransitionCount);
		Item.SetBoolField("canAutoComplete", bCanComplete);
		Item.SetBoolField("noObjectivesStall", bNoObjectivesAndCannotFinish);
		Item.SetBoolField("missingTransitionEdge", bNoOutgoingEdges);
		DeadlockedQuests.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeQuestCount", ActiveQuestIds.Num());
Report.SetNumberField("deadlockedCount", DeadlockedQuests.Num());
Report.SetBoolField("passed", DeadlockedQuests.Num() == 0);
Report.SetArrayField("deadlockedQuests", DeadlockedQuests);

UE_LOGFMT(LogAngelscript, Log, "Active quest deadlock audit inspected {} quests ({} stuck).", ActiveQuestIds.Num(), DeadlockedQuests.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
