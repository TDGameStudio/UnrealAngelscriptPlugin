/**
 * @version v1
 * @summary Generate an executive runtime memory and garbage collection health report combining platform RAM, GUObjectArray, GC pauses, clusters, and world leak checks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * run-comprehensive-memory-and-gc-health-report
 */
/**
 * @begin run-comprehensive-memory-and-gc-health-report
 * @summary Aggregates FPlatformMemory, GUObjectArray headroom, last GC timing, cluster stats, and active world counts into a single health JSON payload.
 * @topic CodeMode
 */
float BytesPerMB = 1024.0f * 1024.0f;
FPlatformMemoryStats MemStats = FPlatformMemory::GetStats();
FGCPerformanceStats GCStats = GCDebug::GetLastGCStats();
FGCClusterStats ClusterStats = GCDebug::GetClusterStats();

int32 MaxUObjects = GUObjectArray::GetMaxObjects();
int32 UsedUObjects = GUObjectArray::GetObjectArrayNum();
float UObjectUsagePct = MaxUObjects > 0 ? (float(UsedUObjects) / float(MaxUObjects)) * 100.0f : 0.0f;

TArray<UWorld> ActiveWorlds;
Engine::GetAllWorlds(ActiveWorlds);

float UsedPhysicalMB = float(MemStats.UsedPhysical) / BytesPerMB;
float PeakPhysicalMB = float(MemStats.PeakUsedPhysical) / BytesPerMB;
float TotalGCHitchMs = GCStats.MarkTimeMs + GCStats.SweepTimeMs + GCStats.ClusterVerifyTimeMs;

FJsonArray Alerts;
if (UsedPhysicalMB > 4096.0f)
{
	Alerts.AddString(f"Physical RAM {UsedPhysicalMB} MB exceeds 4096 MB budget.");
}
if (UObjectUsagePct > 75.0f)
{
	Alerts.AddString(f"GUObjectArray utilization {UObjectUsagePct}% exceeds 75% threshold.");
}
if (TotalGCHitchMs > 8.0f)
{
	Alerts.AddString(f"Last GC blocking hitch {TotalGCHitchMs} ms exceeds 8 ms frame budget.");
}
if (ActiveWorlds.Num() > 2)
{
	Alerts.AddString(f"Detected {ActiveWorlds.Num()} active UWorlds; inspect for PIE or travel leaks.");
}

FJsonObject MemoryObj;
MemoryObj.SetNumberField("usedPhysicalMB", UsedPhysicalMB);
MemoryObj.SetNumberField("peakPhysicalMB", PeakPhysicalMB);
MemoryObj.SetNumberField("usedVirtualMB", float(MemStats.UsedVirtual) / BytesPerMB);

FJsonObject UObjectObj;
UObjectObj.SetNumberField("allocatedSlots", UsedUObjects);
UObjectObj.SetNumberField("maxObjects", MaxUObjects);
UObjectObj.SetNumberField("utilizationPercent", UObjectUsagePct);

FJsonObject GCObj;
GCObj.SetNumberField("lastBlockingHitchMs", TotalGCHitchMs);
GCObj.SetNumberField("activeClusters", ClusterStats.NumActiveClusters);
GCObj.SetNumberField("dissolvedClusters", ClusterStats.NumDissolvedClusters);

FJsonObject Report;
Report.SetObjectField("platformMemory", MemoryObj);
Report.SetObjectField("uobjectArray", UObjectObj);
Report.SetObjectField("garbageCollection", GCObj);
Report.SetNumberField("activeWorldCount", ActiveWorlds.Num());
Report.SetNumberField("alertCount", Alerts.Num());
Report.SetArrayField("alerts", Alerts);
Report.SetStringField("overallStatus", Alerts.Num() == 0 ? "HEALTHY" : "ATTENTION_REQUIRED");

if (Alerts.Num() > 0)
{
	Warning(f"Memory/GC health report flagged {Alerts.Num()} alerts (RAM {UsedPhysicalMB} MB, UObjects {UObjectUsagePct}%, GC {TotalGCHitchMs} ms).");
}
else
{
	Log(f"Memory/GC health report HEALTHY (RAM {UsedPhysicalMB} MB, UObjects {UObjectUsagePct}%, GC {TotalGCHitchMs} ms).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
