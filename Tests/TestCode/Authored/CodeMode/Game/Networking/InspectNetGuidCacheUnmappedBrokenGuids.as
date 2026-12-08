/**
 * @version v1
 * @summary Audit UNetDriver FNetGUIDCache for unmapped, broken, or orphaned network GUID entries causing unresolved references.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-net-guid-cache-unmapped-broken-guids
 */
/**
 * @begin inspect-net-guid-cache-unmapped-broken-guids
 * @summary Inspect UNetDriver GuidCache lookup tables to count static, dynamic, unmapped, and broken FNetworkGUID entries.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for FNetGUIDCache audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

FNetGuidCacheSummary Summary = NetDebug::InspectNetGuidCache(NetDriver);

FJsonArray BrokenSamples;
for (int32 Index = 0; Index < Summary.BrokenGuidPaths.Num(); ++Index)
{
	BrokenSamples.AddString(Summary.BrokenGuidPaths[Index]);
}

FJsonObject Report;
Report.SetStringField("netDriver", NetDriver.NetDriverName.ToString());
Report.SetNumberField("totalObjectLookupEntries", Summary.TotalObjectLookupEntries);
Report.SetNumberField("staticGuidCount", Summary.StaticGuidCount);
Report.SetNumberField("dynamicGuidCount", Summary.DynamicGuidCount);
Report.SetNumberField("unmappedGuidCount", Summary.UnmappedGuidCount);
Report.SetNumberField("brokenGuidCount", Summary.BrokenGuidCount);
Report.SetNumberField("pendingGuidLoads", Summary.PendingGuidLoads);
Report.SetArrayField("brokenGuidPaths", BrokenSamples);

if (Summary.BrokenGuidCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "FNetGUIDCache contains {} broken GUIDs and {} unmapped GUIDs.", Summary.BrokenGuidCount, Summary.UnmappedGuidCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "FNetGUIDCache healthy: {} entries (Static={}, Dynamic={}, Unmapped={}).", Summary.TotalObjectLookupEntries, Summary.StaticGuidCount, Summary.DynamicGuidCount, Summary.UnmappedGuidCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
