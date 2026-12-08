/**
 * @version v1
 * @summary Inspect server RPC _Validate rejection counts and disconnect triggers to diagnose malformed client bursts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-server-rpc-validation-failures
 */
/**
 * @begin detect-server-rpc-validation-failures
 * @summary Query UNetDriver Server RPC validation failure telemetry to distinguish false-positive rejections from malicious client payloads.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for server RPC validation failure inspection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("No active UNetDriver available.");
}

TArray<FRpcValidationFailureEvent> Failures = NetDebug::GetRpcValidationFailures(NetDriver);

TMap<FString, int32> FailuresByFunction;
int32 ConnectionsClosedForValidation = 0;
FJsonArray RecentEvents;

for (int32 EvIdx = 0; EvIdx < Failures.Num(); ++EvIdx)
{
	FRpcValidationFailureEvent Ev = Failures[EvIdx];
	if (Ev.bTriggeredDisconnect)
	{
		ConnectionsClosedForValidation += 1;
	}

	int32 Existing = FailuresByFunction.Contains(Ev.FunctionName) ? FailuresByFunction[Ev.FunctionName] : 0;
	FailuresByFunction.Add(Ev.FunctionName, Existing + 1);

	if (RecentEvents.Num() < 25)
	{
		FJsonObject EvObj;
		EvObj.SetStringField("functionName", Ev.FunctionName);
		EvObj.SetStringField("actorName", Ev.TargetActorName);
		EvObj.SetStringField("clientAddress", Ev.ClientAddress);
		EvObj.SetBoolField("triggeredDisconnect", Ev.bTriggeredDisconnect);
		EvObj.SetNumberField("worldTimeSeconds", Ev.TimestampSeconds);
		RecentEvents.AddObject(EvObj);
	}
}

FJsonObject FunctionBreakdown;
for (auto& __Pair : FailuresByFunction)
{
	auto FuncName = __Pair.Key;
	auto FailCount = __Pair.Value;
	FunctionBreakdown.SetNumberField(FuncName, FailCount);
}

FJsonObject Result;
Result.SetNumberField("totalValidationFailures", Failures.Num());
Result.SetNumberField("disconnectsTriggered", ConnectionsClosedForValidation);
Result.SetObjectField("failuresByFunction", FunctionBreakdown);
Result.SetArrayField("recentFailures", RecentEvents);

if (Failures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "RPC _Validate failures observed: {} events ({} disconnects).", Failures.Num(), ConnectionsClosedForValidation);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Zero server RPC _Validate failures recorded on active UNetDriver.");
}
CodeMode::SetResultJson(Result.SaveToString(false));
/** @end */
