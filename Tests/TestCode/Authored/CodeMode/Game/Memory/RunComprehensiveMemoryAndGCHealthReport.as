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
	Alerts.AddString(FString::Format("Physical RAM {} MB exceeds 4096 MB budget.", UsedPhysicalMB));
}
if (UObjectUsagePct > 75.0f)
{
	Alerts.AddString(FString::Format("GUObjectArray utilization {}% exceeds 75% threshold.", UObjectUsagePct));
}
if (TotalGCHitchMs > 8.0f)
{
	Alerts.AddString(FString::Format("Last GC blocking hitch {} ms exceeds 8 ms frame budget.", TotalGCHitchMs));
}
if (ActiveWorlds.Num() > 2)
{
	Alerts.AddString(FString::Format("Detected {} active UWorlds; inspect for PIE or travel leaks.", ActiveWorlds.Num()));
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
	UE_LOGFMT(LogAngelscript, Warning, "Memory/GC health report flagged {} alerts (RAM {} MB, UObjects {}%, GC {} ms).", Alerts.Num(), UsedPhysicalMB, UObjectUsagePct, TotalGCHitchMs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Memory/GC health report HEALTHY (RAM {} MB, UObjects {}%, GC {} ms).", UsedPhysicalMB, UObjectUsagePct, TotalGCHitchMs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
