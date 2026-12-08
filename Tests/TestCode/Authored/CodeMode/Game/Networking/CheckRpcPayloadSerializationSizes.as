/**
 * @version v1
 * @summary Profile serialized RPC payload bit sizes to flag functions transmitting oversized strings or unquantized arrays.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-rpc-payload-serialization-sizes
 */
/**
 * @begin check-rpc-payload-serialization-sizes
 * @summary Inspect recent FOutBunch RPC serialization bit counts to identify bloated parameter payloads exceeding single-MTU budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for RPC payload size profiling.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

const int32 WarningPayloadBits = 2048;
const int32 PartialBunchSplitBits = 8192;
TArray<FRpcPayloadSizeStat> SizeStats = NetDebug::GetRpcPayloadSizeStats(NetDriver);

int32 SplitTriggeringRpcs = 0;
int32 LargestObservedBits = 0;
FJsonArray OversizedRpcs;

for (int32 SIdx = 0; SIdx < SizeStats.Num(); ++SIdx)
{
	FRpcPayloadSizeStat Stat = SizeStats[SIdx];
	if (Stat.MaxSerializedBits > LargestObservedBits)
	{
		LargestObservedBits = Stat.MaxSerializedBits;
	}
	if (Stat.MaxSerializedBits >= PartialBunchSplitBits)
	{
		SplitTriggeringRpcs += 1;
	}

	if (Stat.MaxSerializedBits >= WarningPayloadBits)
	{
		FJsonObject Entry;
		Entry.SetStringField("function", Stat.FunctionName);
		Entry.SetNumberField("avgBits", Stat.AvgSerializedBits);
		Entry.SetNumberField("maxBits", Stat.MaxSerializedBits);
		Entry.SetBoolField("containsDynamicString", Stat.bHasStringParameter);
		Entry.SetBoolField("containsDynamicArray", Stat.bHasArrayParameter);
		Entry.SetBoolField("causesPartialBunchSplit", Stat.MaxSerializedBits >= PartialBunchSplitBits);
		OversizedRpcs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("profiledRpcCount", SizeStats.Num());
Report.SetNumberField("largestObservedBits", LargestObservedBits);
Report.SetNumberField("partialBunchTriggerCount", SplitTriggeringRpcs);
Report.SetArrayField("oversizedRpcs", OversizedRpcs);

UE_LOGFMT(LogAngelscript, Log, "RPC payload sizing: {} profiled, max={} bits, {} oversized, {} causing partial bunches.", SizeStats.Num(), LargestObservedBits, OversizedRpcs.Num(), SplitTriggeringRpcs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
