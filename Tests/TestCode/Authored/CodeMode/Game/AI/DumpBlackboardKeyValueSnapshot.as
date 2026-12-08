/**
 * @version v1
 * @summary Captures a complete structured Blackboard key-value snapshot across tagged AI agents via Clang C++ Blackboard::DumpAllKeys.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * dump-blackboard-key-value-snapshot
 */
/**
 * @begin dump-blackboard-key-value-snapshot
 * @summary Iterates DebugAI-tagged pawns, dumps every UBlackboardComponent key type and value, and emits a JSON diagnostic snapshot.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Blackboard snapshot dump.");
}

TArray<AActor> DebugActors;
GetAllActorsOfClassWithTag(FName("DebugAI"), DebugActors);

FJsonArray AgentSnapshots;
int32 TotalKeysDumped = 0;

for (int32 Index = 0; Index < DebugActors.Num(); ++Index)
{
	APawn Pawn = Cast<APawn>(DebugActors[Index]);
	if (Pawn == nullptr)
	{
		continue;
	}

	AAIController AI = Cast<AAIController>(Pawn.GetController());
	if (AI == nullptr || AI.GetBlackboardComponent() == nullptr)
	{
		continue;
	}

	UBlackboardComponent BB = AI.GetBlackboardComponent();
	TArray<FBlackboardKeyDump> KeyDumps = Blackboard::DumpAllKeys(BB);
	TotalKeysDumped += KeyDumps.Num();

	FJsonArray KeysJson;
	for (int32 KeyIdx = 0; KeyIdx < KeyDumps.Num(); ++KeyIdx)
	{
		FBlackboardKeyDump Dump = KeyDumps[KeyIdx];
		FJsonObject KeyObj;
		KeyObj.SetStringField("name", FString::Format("{}", Dump.KeyName));
		KeyObj.SetStringField("type", Dump.KeyTypeName);
		KeyObj.SetStringField("value", Dump.ValueText);
		KeyObj.SetBoolField("isNull", Dump.bIsValueNull);
		KeyObj.SetBoolField("isInstanceSynced", Dump.bIsInstanceSynced);
		KeysJson.AddObject(KeyObj);
	}

	FJsonObject AgentObj;
	AgentObj.SetStringField("pawn", Pawn.GetActorNameOrLabel());
	AgentObj.SetStringField("controller", AI.GetActorNameOrLabel());
	AgentObj.SetNumberField("keyCount", KeyDumps.Num());
	AgentObj.SetArrayField("keys", KeysJson);
	AgentSnapshots.AddObject(AgentObj);
}

FJsonObject Report;
Report.SetNumberField("worldTimeSeconds", World.GetTimeSeconds());
Report.SetNumberField("agentsSnapshotted", AgentSnapshots.Num());
Report.SetNumberField("totalKeysDumped", TotalKeysDumped);
Report.SetArrayField("snapshots", AgentSnapshots);

UE_LOGFMT(LogAngelscript, Log, "Blackboard snapshot dumped {} keys across {} DebugAI agents.", TotalKeysDumped, AgentSnapshots.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
