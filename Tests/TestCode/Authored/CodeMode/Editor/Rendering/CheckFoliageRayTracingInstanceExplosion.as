/**
 * @version v1
 * @summary Audits instanced foliage types visible in Ray Tracing to prevent dense grass and groundcover from exploding TLAS instance counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-foliage-ray-tracing-instance-explosion
 */
/**
 * @begin check-foliage-ray-tracing-instance-explosion
 * @summary Queries FoliageAudit::GetFoliageTypeStats and flags foliage types with bVisibleInRayTracing enabled above 5,000 instances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

int32 MaxRtFoliageInstancesPerType = 5000;
TArray<FFoliageTypeAuditStats> FoliageStats;
FoliageAudit::GetFoliageTypeStats(World, FoliageStats);

FJsonArray ExplodingFoliageTypes;
int32 TotalRtFoliageInstances = 0;

for (int32 Index = 0; Index < FoliageStats.Num(); ++Index)
{
	FFoliageTypeAuditStats EntryStats = FoliageStats[Index];
	if (!EntryStats.bVisibleInRayTracing)
	{
		continue;
	}

	TotalRtFoliageInstances += EntryStats.InstanceCount;
	if (EntryStats.InstanceCount > MaxRtFoliageInstancesPerType)
	{
		FJsonObject Entry;
		Entry.SetStringField("foliageTypePath", EntryStats.FoliageTypePath);
		Entry.SetNumberField("instanceCount", EntryStats.InstanceCount);
		Entry.SetBoolField("castDynamicShadow", EntryStats.bCastDynamicShadow);
		Entry.SetStringField("recommendation", "Disable bVisibleInRayTracing on dense groundcover or set RayTracingGroupCullingPriority.");
		ExplodingFoliageTypes.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("maxRtFoliageInstancesPerType", MaxRtFoliageInstancesPerType);
Report.SetNumberField("totalRtFoliageInstances", TotalRtFoliageInstances);
Report.SetNumberField("explodingFoliageTypeCount", ExplodingFoliageTypes.Num());
Report.SetArrayField("explodingFoliageTypes", ExplodingFoliageTypes);

if (ExplodingFoliageTypes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} foliage types exceeding {} Ray Tracing instances ({} total).", ExplodingFoliageTypes.Num(), MaxRtFoliageInstancesPerType, TotalRtFoliageInstances);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Foliage Ray Tracing instance count is within limits ({} total instances).", TotalRtFoliageInstances);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
