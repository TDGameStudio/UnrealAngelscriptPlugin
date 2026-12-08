/**
 * @version v1
 * @summary Audit active quest completion flags against live world gate and switch actors to detect world-state desyncs after checkpoint reloads.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-quest-state-vs-world-flags
 */
/**
 * @begin validate-quest-state-vs-world-flags
 * @summary Compares completed quest flags in QuestDebug against QuestGate actors in the level to flag locked doors that should already be unlocked.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for quest-to-world flag synchronization audit.");
}

TArray<AActor> QuestGates;
GetAllActorsOfClassWithTag(FName("QuestGate"), QuestGates);

FJsonArray Desyncs;

for (int32 Idx = 0; Idx < QuestGates.Num(); ++Idx)
{
	AActor Gate = QuestGates[Idx];
	if (Gate == nullptr)
	{
		continue;
	}

	FName RequiredQuest = QuestDebug::GetActorRequiredQuestId(Gate);
	if (RequiredQuest == NAME_None)
	{
		continue;
	}

	bool bQuestCompleted = QuestDebug::IsQuestCompleted(World, RequiredQuest);
	bool bGateUnlocked = QuestDebug::IsWorldGateUnlocked(Gate);

	if (bQuestCompleted && !bGateUnlocked)
	{
		FJsonObject Item;
		Item.SetStringField("gateActor", Gate.GetActorNameOrLabel());
		Item.SetStringField("requiredQuest", RequiredQuest.ToString());
		Item.SetStringField("issue", "CompletedQuestGateStillLocked");
		Desyncs.AddObject(Item);
	}
	else if (!bQuestCompleted && bGateUnlocked)
	{
		FJsonObject Item;
		Item.SetStringField("gateActor", Gate.GetActorNameOrLabel());
		Item.SetStringField("requiredQuest", RequiredQuest.ToString());
		Item.SetStringField("issue", "GateUnlockedBeforeQuestCompletion");
		Desyncs.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("gatesChecked", QuestGates.Num());
Report.SetNumberField("desyncCount", Desyncs.Num());
Report.SetBoolField("passed", Desyncs.Num() == 0);
Report.SetArrayField("desyncs", Desyncs);

UE_LOGFMT(LogAngelscript, Log, "Quest world-flag sync audit checked {} quest gates ({} state desyncs).", QuestGates.Num(), Desyncs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
