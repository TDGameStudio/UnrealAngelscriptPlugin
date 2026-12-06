/**
 * @version v1
 * @summary Audits all runtime BlackboardComponents via Clang C++ DumpAllKeys to detect null TargetActor keys during active combat.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-blackboard-null-target-keys
 */
/**
 * @begin check-blackboard-null-target-keys
 * @summary Calls Blackboard::DumpAllKeys on each AIController blackboard to find null target object keys while combat flags are enabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Blackboard null-target audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray NullTargetViolations;
int32 InspectedBlackboards = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	UBlackboardComponent BB = AI.GetBlackboardComponent();
	if (BB == nullptr)
	{
		continue;
	}

	InspectedBlackboards += 1;
	TArray<FBlackboardKeyDump> Keys = Blackboard::DumpAllKeys(BB);
	bool bInCombat = false;
	bool bHasNullTarget = false;
	FString TargetKeyName = "";

	for (int32 KeyIdx = 0; KeyIdx < Keys.Num(); ++KeyIdx)
	{
		FBlackboardKeyDump Entry = Keys[KeyIdx];
		if (Entry.KeyName == n"IsInCombat" && Entry.ValueText == "true")
		{
			bInCombat = true;
		}
		if ((Entry.KeyName == n"TargetActor" || Entry.KeyName == n"EnemyActor") && Entry.bIsValueNull)
		{
			bHasNullTarget = true;
			TargetKeyName = f"{Entry.KeyName}";
		}
	}

	if (bInCombat && bHasNullTarget)
	{
		FJsonObject Violation;
		Violation.SetStringField("controller", AI.GetActorNameOrLabel());
		Violation.SetStringField("pawn", AI.GetPawn() != nullptr ? AI.GetPawn().GetActorNameOrLabel() : "None");
		Violation.SetStringField("nullKey", TargetKeyName);
		NullTargetViolations.AddObject(Violation);
		Warning(f"AI {AI.GetActorNameOrLabel()} has IsInCombat=true with null Blackboard key {TargetKeyName}.");
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedBlackboards", InspectedBlackboards);
Report.SetNumberField("nullTargetViolationCount", NullTargetViolations.Num());
Report.SetArrayField("violations", NullTargetViolations);

Log(f"Blackboard null-target audit: {NullTargetViolations.Num()} combat-without-target violations across {InspectedBlackboards} blackboards.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
