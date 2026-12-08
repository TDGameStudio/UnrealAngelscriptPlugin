/**
 * @version v1
 * @summary Detect reliable RPC frequency storms across active connections that risk overflowing actor channel reliable buffers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-reliable-rpc-frequency-storms
 */
/**
 * @begin detect-reliable-rpc-frequency-storms
 * @summary Sample per-function reliable Server and Client RPC call rates from UNetDriver telemetry to flag burst storms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for reliable RPC storm detection.");
}

UNetDriver Driver = World.GetNetDriver();
if (Driver == nullptr)
{
	Throw("No active UNetDriver found in current world.");
}

const float32 StormCallsPerSecond = 20.0f;
const float32 SampleWindowSeconds = 5.0f;
TArray<FRpcFrequencyRecord> RpcRecords = NetDebug::GetReliableRpcFrequency(Driver, SampleWindowSeconds);

TMap<FString, int32> StormHitsByClass;
FJsonArray StormFunctions;
int32 TotalReliableCalls = 0;

for (int32 i = 0; i < RpcRecords.Num(); ++i)
{
	FRpcFrequencyRecord Rec = RpcRecords[i];
	TotalReliableCalls += Rec.CallCountInWindow;
	float32 CallsPerSec = SampleWindowSeconds > 0.0f ? float32(Rec.CallCountInWindow) / SampleWindowSeconds : 0.0f;

	if (CallsPerSec >= StormCallsPerSecond)
	{
		int32 PrevCount = StormHitsByClass.Contains(Rec.OwnerClassName) ? StormHitsByClass[Rec.OwnerClassName] : 0;
		StormHitsByClass.Add(Rec.OwnerClassName, PrevCount + 1);

		FJsonObject Row;
		Row.SetStringField("ownerClass", Rec.OwnerClassName);
		Row.SetStringField("functionName", Rec.FunctionName);
		Row.SetStringField("direction", Rec.RpcDirection);
		Row.SetNumberField("callsPerSec", CallsPerSec);
		Row.SetNumberField("peakBurstInSingleFrame", Rec.PeakCallsInSingleFrame);
		Row.SetNumberField("totalBytesSent", Rec.TotalBytesSent);
		StormFunctions.AddObject(Row);
	}
}

FJsonObject ClassSummary;
for (auto& __Pair : StormHitsByClass)
{
	auto ClassName = __Pair.Key;
	auto OffendingFuncs = __Pair.Value;
	ClassSummary.SetNumberField(ClassName, OffendingFuncs);
}

FJsonObject Payload;
Payload.SetNumberField("sampleWindowSeconds", SampleWindowSeconds);
Payload.SetNumberField("totalReliableCalls", TotalReliableCalls);
Payload.SetNumberField("stormFunctionCount", StormFunctions.Num());
Payload.SetObjectField("offendingClasses", ClassSummary);
Payload.SetArrayField("stormFunctions", StormFunctions);

if (StormFunctions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Reliable RPC storm detected: {} functions exceeded {} calls/sec.", StormFunctions.Num(), StormCallsPerSecond);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Reliable RPC rates healthy across {} tracked functions ({} calls in {}s).", RpcRecords.Num(), TotalReliableCalls, SampleWindowSeconds);
}
CodeMode::SetResultJson(Payload.SaveToString(false));
/** @end */
