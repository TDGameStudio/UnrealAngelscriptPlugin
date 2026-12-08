/**
 * @version v1
 * @summary Audit QuestTrigger actors and volumes in the active world to verify overlap collision is enabled and paired target actors are present.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-quest-trigger-connectivity
 */
/**
 * @begin check-quest-trigger-connectivity
 * @summary Inspects all QuestTrigger tagged actors for active overlap primitives and validates that any NextStep:<Tag> links resolve to live world actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for quest trigger chain audit.");
}

TArray<AActor> Triggers;
GetAllActorsOfClassWithTag(FName("QuestTrigger"), Triggers);

FJsonArray BrokenTriggers;
int32 LinksValidated = 0;

for (int32 Idx = 0; Idx < Triggers.Num(); ++Idx)
{
	AActor Trigger = Triggers[Idx];
	if (Trigger == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Trigger.GetComponentsByClass(Prims);
	bool bCanOverlap = false;
	for (int32 PIdx = 0; PIdx < Prims.Num(); ++PIdx)
	{
		if (Prims[PIdx] != nullptr && Prims[PIdx].GetGenerateOverlapEvents() && Prims[PIdx].GetCollisionEnabled() != ECollisionEnabled::NoCollision)
		{
			bCanOverlap = true;
			break;
		}
	}

	bool bMissingTargetLink = false;
	FString MissingTagName;
	for (int32 TIdx = 0; TIdx < Trigger.Tags.Num(); ++TIdx)
	{
		FString TagStr = Trigger.Tags[TIdx].ToString();
		if (TagStr.StartsWith("NextStep:"))
		{
			LinksValidated += 1;
			FString TargetTagStr = TagStr.RightChop(9);
			TArray<AActor> Targets;
			GetAllActorsOfClassWithTag(FName(TargetTagStr), Targets);
			if (Targets.Num() == 0)
			{
				bMissingTargetLink = true;
				MissingTagName = TargetTagStr;
			}
		}
	}

	if (!bCanOverlap || bMissingTargetLink)
	{
		FJsonObject Item;
		Item.SetStringField("trigger", Trigger.GetActorNameOrLabel());
		Item.SetBoolField("overlapEnabled", bCanOverlap);
		Item.SetBoolField("missingTargetLink", bMissingTargetLink);
		Item.SetStringField("missingTargetTag", MissingTagName);
		BrokenTriggers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("triggersChecked", Triggers.Num());
Report.SetNumberField("linksValidated", LinksValidated);
Report.SetNumberField("brokenTriggerCount", BrokenTriggers.Num());
Report.SetBoolField("passed", BrokenTriggers.Num() == 0);
Report.SetArrayField("brokenTriggers", BrokenTriggers);

UE_LOGFMT(LogAngelscript, Log, "Quest trigger chain audit checked {} triggers and {} links ({} broken).", Triggers.Num(), LinksValidated, BrokenTriggers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
