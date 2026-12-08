/**
 * @version v1
 * @summary Detect high-frequency Reliable NetMulticast RPCs that stall actor channels on packet-lossy clients.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-reliable-multicast-abuse
 */
/**
 * @begin detect-reliable-multicast-abuse
 * @summary Scan live replicated actor UFunctions and dispatch counters for Reliable NetMulticast RPCs firing repeatedly during gameplay.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for Reliable NetMulticast abuse detection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Active UNetDriver is missing.");
}

TArray<FReliableMulticastUsage> Usages = NetDebug::ScanReliableMulticastUsage(NetDriver);

int32 HighRateOffenders = 0;
int32 TotalReliableMulticastCalls = 0;
FJsonArray OffenderList;

for (int32 UIdx = 0; UIdx < Usages.Num(); ++UIdx)
{
	FReliableMulticastUsage Usage = Usages[UIdx];
	TotalReliableMulticastCalls += Usage.CallCountLastMinute;

	bool bIsFrequent = Usage.CallCountLastMinute >= 30;
	if (bIsFrequent)
	{
		HighRateOffenders += 1;
	}

	if (bIsFrequent || Usage.bCalledOnTickOrTimer)
	{
		FJsonObject Item;
		Item.SetStringField("ownerClass", Usage.OwnerClassName);
		Item.SetStringField("functionName", Usage.FunctionName);
		Item.SetNumberField("callsLastMinute", Usage.CallCountLastMinute);
		Item.SetBoolField("calledOnTickOrTimer", Usage.bCalledOnTickOrTimer);
		Item.SetNumberField("avgAffectedClients", Usage.AvgClientCount);
		OffenderList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("reliableMulticastFunctionsSeen", Usages.Num());
Report.SetNumberField("totalCallsLastMinute", TotalReliableMulticastCalls);
Report.SetNumberField("highRateOffenderCount", HighRateOffenders);
Report.SetArrayField("offenders", OffenderList);

if (HighRateOffenders > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} high-frequency Reliable NetMulticast RPCs risking client channel stalls.", HighRateOffenders);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} Reliable NetMulticast RPCs; no high-frequency abuse detected.", Usages.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
