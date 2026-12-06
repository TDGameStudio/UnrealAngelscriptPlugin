/**
 * @version v1
 * @summary Detects Blackboard object keys referencing actors that are hidden, pending kill, or being destroyed without cleanup.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-stale-blackboard-actor-references
 */
/**
 * @begin detect-stale-blackboard-actor-references
 * @summary Inspects non-null Object keys across all runtime UBlackboardComponents to surface stale or dying actor references.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for stale Blackboard actor reference scan.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray StaleReferences;
int32 ObjectKeysScanned = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr || AI.GetBlackboardComponent() == nullptr)
	{
		continue;
	}

	UBlackboardComponent BB = AI.GetBlackboardComponent();
	TArray<FBlackboardKeyDump> Keys = Blackboard::DumpAllKeys(BB);

	for (int32 KeyIdx = 0; KeyIdx < Keys.Num(); ++KeyIdx)
	{
		FBlackboardKeyDump Dump = Keys[KeyIdx];
		if (Dump.KeyTypeName != "BlackboardKeyType_Object" || Dump.bIsValueNull)
		{
			continue;
		}

		ObjectKeysScanned += 1;
		UObject RefObj = BB.GetValueAsObject(Dump.KeyName);
		AActor RefActor = Cast<AActor>(RefObj);
		if (RefActor != nullptr && (RefActor.IsActorBeingDestroyed() || RefActor.IsHidden()))
		{
			FJsonObject Issue;
			Issue.SetStringField("controller", AI.GetActorNameOrLabel());
			Issue.SetStringField("keyName", f"{Dump.KeyName}");
			Issue.SetStringField("referencedActor", RefActor.GetActorNameOrLabel());
			Issue.SetBoolField("beingDestroyed", RefActor.IsActorBeingDestroyed());
			Issue.SetBoolField("isHidden", RefActor.IsHidden());
			StaleReferences.AddObject(Issue);
			Warning(f"AI {AI.GetActorNameOrLabel()} Blackboard key {Dump.KeyName} points to hidden/dying actor {RefActor.GetActorNameOrLabel()}.");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("objectKeysScanned", ObjectKeysScanned);
Report.SetNumberField("staleReferenceCount", StaleReferences.Num());
Report.SetArrayField("staleReferences", StaleReferences);

Log(f"Stale Blackboard reference audit: {StaleReferences.Num()} stale actor refs across {ObjectKeysScanned} object keys.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
