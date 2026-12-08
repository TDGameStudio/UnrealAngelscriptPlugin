/**
 * @version v1
 * @summary Inspect Iris UNetObjectConnectionFilter per-connection allow and deny masks for visibility anomalies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-iris-connection-filter-exclusions
 */
/**
 * @begin inspect-iris-connection-filter-exclusions
 * @summary Query Iris connection-specific filter bitmasks to detect connections missing required gameplay actors or leaking restricted objects.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris connection filter audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
if (RepSystem == nullptr)
{
	Throw("Iris UReplicationSystem is not enabled on this UNetDriver.");
}

TArray<FIrisConnectionFilterReport> FilterReports = IrisDebug::GetConnectionFilterReports(RepSystem);

int32 TotalExplicitAllows = 0;
int32 TotalExplicitDenies = 0;
int32 ZeroVisibleObjectConnections = 0;
FJsonArray ConnectionSummaries;

for (int32 Idx = 0; Idx < FilterReports.Num(); ++Idx)
{
	FIrisConnectionFilterReport Entry = FilterReports[Idx];
	TotalExplicitAllows += Entry.ExplicitAllowedCount;
	TotalExplicitDenies += Entry.ExplicitDeniedCount;

	if (Entry.TotalFilteredInObjects == 0)
	{
		ZeroVisibleObjectConnections += 1;
	}

	if (Entry.TotalFilteredInObjects == 0 || Entry.ExplicitDeniedCount > 128 || Entry.MismatchedOwnerVisibilityCount > 0)
	{
		FJsonObject ConnObj;
		ConnObj.SetNumberField("connectionId", Entry.ConnectionId);
		ConnObj.SetStringField("remoteAddr", Entry.RemoteAddress);
		ConnObj.SetNumberField("filteredInObjects", Entry.TotalFilteredInObjects);
		ConnObj.SetNumberField("explicitAllowed", Entry.ExplicitAllowedCount);
		ConnObj.SetNumberField("explicitDenied", Entry.ExplicitDeniedCount);
		ConnObj.SetNumberField("ownerVisibilityMismatches", Entry.MismatchedOwnerVisibilityCount);
		ConnectionSummaries.AddObject(ConnObj);
	}
}

FJsonObject Report;
Report.SetNumberField("connectionCount", FilterReports.Num());
Report.SetNumberField("totalExplicitAllows", TotalExplicitAllows);
Report.SetNumberField("totalExplicitDenies", TotalExplicitDenies);
Report.SetNumberField("zeroVisibleConnections", ZeroVisibleObjectConnections);
Report.SetArrayField("flaggedConnections", ConnectionSummaries);

UE_LOGFMT(LogAngelscript, Log, "Iris connection filters: {} connections, allows={}, denies={}, flagged={}.", FilterReports.Num(), TotalExplicitAllows, TotalExplicitDenies, ConnectionSummaries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
