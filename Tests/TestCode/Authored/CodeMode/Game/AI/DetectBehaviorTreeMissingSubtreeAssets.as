/**
 * @version v1
 * @summary Audits BehaviorTree dynamic subtree injection slots to detect missing or unset RunBehaviorDynamic assets stalling AI branches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-behavior-tree-missing-subtree-assets
 */
/**
 * @begin detect-behavior-tree-missing-subtree-assets
 * @summary Queries BTDebug::GetDynamicSubtrees on running UBehaviorTreeComponents to flag unbound dynamic gameplay-tag injection slots.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for BehaviorTree dynamic subtree audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray MissingSubtrees;
int32 TotalSlotsChecked = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	UBehaviorTreeComponent BTComp = Cast<UBehaviorTreeComponent>(AI.GetBrainComponent());
	if (BTComp == nullptr)
	{
		continue;
	}

	TArray<FBTDynamicSubtreeSlot> Slots = BTDebug::GetDynamicSubtrees(BTComp);
	for (int32 SlotIdx = 0; SlotIdx < Slots.Num(); ++SlotIdx)
	{
		FBTDynamicSubtreeSlot Slot = Slots[SlotIdx];
		TotalSlotsChecked += 1;

		if (Slot.InjectedAssetPath.IsEmpty())
		{
			FJsonObject Issue;
			Issue.SetStringField("controller", AI.GetActorNameOrLabel());
			Issue.SetStringField("injectionTag", Slot.InjectionTagName);
			Issue.SetStringField("nodeName", Slot.NodeName);
			MissingSubtrees.AddObject(Issue);
			UE_LOGFMT(LogAngelscript, Warning, "AI {} has empty dynamic subtree slot for tag {}.", AI.GetActorNameOrLabel(), Slot.InjectionTagName);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalDynamicSlots", TotalSlotsChecked);
Report.SetNumberField("emptySlotCount", MissingSubtrees.Num());
Report.SetArrayField("missingSubtrees", MissingSubtrees);

UE_LOGFMT(LogAngelscript, Log, "Dynamic subtree audit: {} unbound slots out of {} dynamic injection points.", MissingSubtrees.Num(), TotalSlotsChecked);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
