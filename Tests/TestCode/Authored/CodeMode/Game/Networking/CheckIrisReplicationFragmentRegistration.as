/**
 * @version v1
 * @summary Inspect Iris FReplicationProtocol and FReplicationFragment descriptors to flag classes with oversized replication state.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-iris-replication-fragment-registration
 */
/**
 * @begin check-iris-replication-fragment-registration
 * @summary Query registered Iris replication protocols to report fragment counts, internal state byte sizes, and unoptimized heavy classes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris replication fragment audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
if (RepSystem == nullptr)
{
	Throw("Iris UReplicationSystem is not active.");
}

const int32 HeavyStateByteThreshold = 2048;
const int32 HighFragmentCountThreshold = 12;
TArray<FIrisProtocolDescriptor> Protocols = IrisDebug::GetRegisteredProtocols(RepSystem);

int32 TotalInternalStateBytes = 0;
FJsonArray HeavyProtocols;

for (int32 Idx = 0; Idx < Protocols.Num(); ++Idx)
{
	FIrisProtocolDescriptor Proto = Protocols[Idx];
	TotalInternalStateBytes += Proto.InternalStateSizeBytes * Proto.ActiveInstanceCount;

	if (Proto.InternalStateSizeBytes >= HeavyStateByteThreshold || Proto.FragmentCount >= HighFragmentCountThreshold)
	{
		FJsonObject Item;
		Item.SetStringField("protocolName", Proto.ProtocolName);
		Item.SetNumberField("fragmentCount", Proto.FragmentCount);
		Item.SetNumberField("internalStateBytes", Proto.InternalStateSizeBytes);
		Item.SetNumberField("activeInstances", Proto.ActiveInstanceCount);
		Item.SetBoolField("usesPushModel", Proto.bSupportsPushModel);
		HeavyProtocols.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("protocolCount", Protocols.Num());
Report.SetNumberField("estimatedTotalStateKB", float32(TotalInternalStateBytes) / 1024.0f);
Report.SetArrayField("heavyProtocols", HeavyProtocols);

UE_LOGFMT(LogAngelscript, Log, "Iris protocols: {} registered, est. {} KB total state, {} heavy protocols.", Protocols.Num(), float32(TotalInternalStateBytes) / 1024.0f, HeavyProtocols.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
