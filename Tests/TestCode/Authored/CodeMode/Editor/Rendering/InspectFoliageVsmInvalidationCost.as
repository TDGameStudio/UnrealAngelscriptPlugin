/**
 * @version v1
 * @summary Audits instanced foliage types for excessive Virtual Shadow Map invalidation cost caused by dynamic shadows without WPO disable distances.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * inspect-foliage-vsm-invalidation-cost
 */
/**
 * @begin inspect-foliage-vsm-invalidation-cost
 * @summary Queries FoliageAudit::GetFoliageTypeStats in the active world and flags high-instance shadow-casting foliage missing WPO distance cutoffs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

int32 HighDensityInstanceThreshold = 1500;
TArray<FFoliageTypeAuditStats> FoliageStats;
FoliageAudit::GetFoliageTypeStats(World, FoliageStats);

FJsonArray RiskyFoliageTypes;
int32 TotalShadowInstances = 0;

for (int32 Index = 0; Index < FoliageStats.Num(); ++Index)
{
	FFoliageTypeAuditStats EntryStats = FoliageStats[Index];
	if (!EntryStats.bCastDynamicShadow)
	{
		continue;
	}

	TotalShadowInstances += EntryStats.InstanceCount;
	bool bUnboundedWpo = EntryStats.bEvaluateWorldPositionOffset && EntryStats.WorldPositionOffsetDisableDistance <= 0;
	bool bHighDensity = EntryStats.InstanceCount >= HighDensityInstanceThreshold;

	if (bUnboundedWpo || (bHighDensity && !EntryStats.bNaniteEnabled))
	{
		FJsonObject Entry;
		Entry.SetStringField("foliageTypePath", EntryStats.FoliageTypePath);
		Entry.SetNumberField("instanceCount", EntryStats.InstanceCount);
		Entry.SetBoolField("evaluateWpo", EntryStats.bEvaluateWorldPositionOffset);
		Entry.SetNumberField("wpoDisableDistanceCm", EntryStats.WorldPositionOffsetDisableDistance);
		Entry.SetBoolField("naniteEnabled", EntryStats.bNaniteEnabled);
		RiskyFoliageTypes.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("foliageTypeCount", FoliageStats.Num());
Report.SetNumberField("totalShadowCastingInstances", TotalShadowInstances);
Report.SetNumberField("riskyFoliageTypeCount", RiskyFoliageTypes.Num());
Report.SetArrayField("riskyFoliageTypes", RiskyFoliageTypes);

if (RiskyFoliageTypes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} foliage types posing VSM cache invalidation or shadow overdraw risks.", RiskyFoliageTypes.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} foliage types passed VSM shadow invalidation checks.", FoliageStats.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
