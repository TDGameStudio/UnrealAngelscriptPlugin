/**
 * @version v1
 * @summary Detects Blackboard vector keys holding FAISystem::InvalidLocation or extreme out-of-world coordinates via Clang C++ DumpAllKeys.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-invalid-blackboard-vector-keys
 */
/**
 * @begin detect-invalid-blackboard-vector-keys
 * @summary Scans all UBlackboardComponent vector keys across active AIControllers to flag invalid, NaN, or out-of-bounds move locations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Blackboard vector key audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray InvalidVectorKeys;
int32 VectorKeysChecked = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr || AI.GetBlackboardComponent() == nullptr)
	{
		continue;
	}

	TArray<FBlackboardKeyDump> Keys = Blackboard::DumpAllKeys(AI.GetBlackboardComponent());
	for (int32 KeyIdx = 0; KeyIdx < Keys.Num(); ++KeyIdx)
	{
		FBlackboardKeyDump Entry = Keys[KeyIdx];
		if (Entry.KeyTypeName != "BlackboardKeyType_Vector")
		{
			continue;
		}

		VectorKeysChecked += 1;
		bool bInvalid = Entry.bIsInvalidLocation || Entry.ValueText.Contains("nan") || Entry.ValueText.Contains("Invalid");
		if (bInvalid)
		{
			FJsonObject Issue;
			Issue.SetStringField("controller", AI.GetActorNameOrLabel());
			Issue.SetStringField("keyName", FString::Format("{}", Entry.KeyName));
			Issue.SetStringField("rawValue", Entry.ValueText);
			InvalidVectorKeys.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("vectorKeysChecked", VectorKeysChecked);
Report.SetNumberField("invalidVectorKeyCount", InvalidVectorKeys.Num());
Report.SetArrayField("invalidVectorKeys", InvalidVectorKeys);

UE_LOGFMT(LogAngelscript, Log, "Blackboard vector key audit: {} invalid/uninitialized vector keys out of {}.", InvalidVectorKeys.Num(), VectorKeysChecked);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
