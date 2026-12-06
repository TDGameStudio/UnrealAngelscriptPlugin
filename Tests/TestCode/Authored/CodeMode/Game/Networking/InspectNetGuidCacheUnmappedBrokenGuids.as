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
	Warning(f"FNetGUIDCache contains {Summary.BrokenGuidCount} broken GUIDs and {Summary.UnmappedGuidCount} unmapped GUIDs.");
}
else
{
	Log(f"FNetGUIDCache healthy: {Summary.TotalObjectLookupEntries} entries (Static={Summary.StaticGuidCount}, Dynamic={Summary.DynamicGuidCount}, Unmapped={Summary.UnmappedGuidCount}).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
