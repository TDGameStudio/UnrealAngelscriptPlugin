/**
 * @version v1
 * @summary Inspect AOnlineBeaconHost and AOnlineBeaconClient connection states, reservation slots, and heartbeat timeouts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-dedicated-server-beacon-conn-health
 */
/**
 * @begin check-dedicated-server-beacon-conn-health
 * @summary Query active OnlineBeaconHost net drivers and beacon client states to detect stale matchmaking reservations or timed-out beacons.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for OnlineBeacon connection health audit.");
}

TArray<FOnlineBeaconHealthEntry> Beacons = NetDebug::GetOnlineBeaconHealth(World);

int32 ActiveHostBeacons = 0;
int32 ActiveClientBeacons = 0;
int32 StaleOrTimedOutBeacons = 0;
FJsonArray BeaconIssues;

for (int32 BIdx = 0; BIdx < Beacons.Num(); ++BIdx)
{
	FOnlineBeaconHealthEntry Entry = Beacons[BIdx];
	if (Entry.bIsHostBeacon)
	{
		ActiveHostBeacons += 1;
	}
	else
	{
		ActiveClientBeacons += 1;
	}

	if (Entry.bHeartbeatTimedOut || Entry.StaleReservationCount > 0 || Entry.ConnectionStateName == "Invalid")
	{
		StaleOrTimedOutBeacons += 1;
		FJsonObject Item;
		Item.SetStringField("beaconActor", Entry.BeaconActorName);
		Item.SetBoolField("isHost", Entry.bIsHostBeacon);
		Item.SetStringField("connectionState", Entry.ConnectionStateName);
		Item.SetNumberField("connectedClients", Entry.ConnectedClientCount);
		Item.SetNumberField("staleReservations", Entry.StaleReservationCount);
		Item.SetNumberField("secondsSinceLastHeartbeat", Entry.SecondsSinceLastHeartbeat);
		BeaconIssues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalBeacons", Beacons.Num());
Report.SetNumberField("hostBeaconCount", ActiveHostBeacons);
Report.SetNumberField("clientBeaconCount", ActiveClientBeacons);
Report.SetNumberField("unhealthyBeaconCount", StaleOrTimedOutBeacons);
Report.SetArrayField("beaconIssues", BeaconIssues);

UE_LOGFMT(LogAngelscript, Log, "OnlineBeacons: {} hosts, {} clients, {} unhealthy or stale.", ActiveHostBeacons, ActiveClientBeacons, StaleOrTimedOutBeacons);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
