/**
 * @version v1
 * @summary Audit native heap allocator fragmentation by comparing OS-committed memory against active allocated bytes and internal waste.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-malloc-binned-fragmentation
 */
/**
 * @begin inspect-malloc-binned-fragmentation
 * @summary Queries FPlatformMemory::GetAllocatorStats() for Binned/Mimalloc OS committed bytes, used bytes, and waste percentage.
 * @topic CodeMode
 */
FGenericMemoryStats AllocStats = FPlatformMemory::GetAllocatorStats();
float BytesPerMB = 1024.0f * 1024.0f;

float OSCommittedMB = float(AllocStats.OSCommittedBytes) / BytesPerMB;
float UsedMB = float(AllocStats.AllocatedBytes) / BytesPerMB;
float CachedFreeMB = float(AllocStats.CachedFreeBytes) / BytesPerMB;
float WasteMB = OSCommittedMB > UsedMB ? (OSCommittedMB - UsedMB) : 0.0f;
float FragmentationPct = OSCommittedMB > 0.0f ? (WasteMB / OSCommittedMB) * 100.0f : 0.0f;

bool bHighFragmentation = FragmentationPct > 30.0f && WasteMB > 128.0f;

FJsonObject Report;
Report.SetStringField("allocatorName", AllocStats.AllocatorName);
Report.SetNumberField("osCommittedMB", OSCommittedMB);
Report.SetNumberField("usedMB", UsedMB);
Report.SetNumberField("cachedFreeMB", CachedFreeMB);
Report.SetNumberField("wasteMB", WasteMB);
Report.SetNumberField("fragmentationPercent", FragmentationPct);
Report.SetBoolField("highFragmentationAlert", bHighFragmentation);

if (bHighFragmentation)
{
	Warning(f"Heap fragmentation alert ({AllocStats.AllocatorName}): {FragmentationPct}% waste ({WasteMB} MB unused out of {OSCommittedMB} MB OS committed).");
}
else
{
	Log(f"Heap allocator ({AllocStats.AllocatorName}) healthy: {UsedMB}/{OSCommittedMB} MB used ({FragmentationPct}% fragmentation).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
