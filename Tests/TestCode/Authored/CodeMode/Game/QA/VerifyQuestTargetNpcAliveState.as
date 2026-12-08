/**
 * @version v1
 * @summary Verify every active quest's required target NPC exists in the live world and is alive to prevent progression soft-locks from missing actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-quest-target-npc-alive-state
 */
/**
 * @begin verify-quest-target-npc-alive-state
 * @summary Resolves required NPC tags from active quest objectives against live world characters and flags missing, hidden, or prematurely killed quest targets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for quest target NPC existence audit.");
}

TArray<FName> QuestIds;
TArray<FName> RequiredNpcTags;
TArray<bool> RequiresAliveFlags;
QuestDebug::GetActiveQuestNpcTargets(World, QuestIds, RequiredNpcTags, RequiresAliveFlags);

FJsonArray SoftLocks;

for (int32 Idx = 0; Idx < QuestIds.Num(); ++Idx)
{
	FName QuestId = QuestIds[Idx];
	FName TargetTag = RequiredNpcTags[Idx];
	bool bMustBeAlive = RequiresAliveFlags[Idx];

	TArray<AActor> MatchedActors;
	GetAllActorsOfClassWithTag(TargetTag, MatchedActors);

	if (MatchedActors.Num() == 0)
	{
		FJsonObject Item;
		Item.SetStringField("questId", QuestId.ToString());
		Item.SetStringField("targetNpcTag", TargetTag.ToString());
		Item.SetStringField("issue", "TargetNpcMissingFromWorld");
		SoftLocks.AddObject(Item);
		continue;
	}

	bool bFoundValidActor = false;
	for (int32 MIdx = 0; MIdx < MatchedActors.Num(); ++MIdx)
	{
		AActor Candidate = MatchedActors[MIdx];
		if (Candidate == nullptr || Candidate.IsHidden())
		{
			continue;
		}
		if (bMustBeAlive && GASDebug::HasGameplayTag(Candidate, FName("State.Dead")))
		{
			continue;
		}
		bFoundValidActor = true;
		break;
	}

	if (!bFoundValidActor)
	{
		FJsonObject Item;
		Item.SetStringField("questId", QuestId.ToString());
		Item.SetStringField("targetNpcTag", TargetTag.ToString());
		Item.SetNumberField("matchedCount", MatchedActors.Num());
		Item.SetStringField("issue", "TargetNpcDeadOrHidden");
		SoftLocks.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("npcTargetsChecked", QuestIds.Num());
Report.SetNumberField("softLockCount", SoftLocks.Num());
Report.SetBoolField("passed", SoftLocks.Num() == 0);
Report.SetArrayField("softLocks", SoftLocks);

UE_LOGFMT(LogAngelscript, Log, "Quest NPC target audit checked {} targets ({} potential soft-locks).", QuestIds.Num(), SoftLocks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
