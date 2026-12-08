/**
 * @version v1
 * @summary Audits instanced foliage types for excessive instance counts, missing cull distances, and dynamic shadow casting on dense groundcover.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:WorldPartitionStreaming
 *
 * inspect-instanced-foliage-density-cull
 */
/**
 * @begin inspect-instanced-foliage-density-cull
 * @summary Calls FoliageAudit::GetFoliageTypeStats to inspect per-type instance counts, end cull distance, and dynamic shadow settings, flagging unculled high-density foliage.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for foliage type statistics audit.");
}

TArray<FJsonObject> FoliageStats;
FoliageAudit::GetFoliageTypeStats(World, FoliageStats);

const int32 HighDensityInstanceThreshold = 5000;
int32 TotalInstances = 0;
FJsonArray UnculledTypes;
FJsonArray DenseShadowCasters;

for (int32 Index = 0; Index < FoliageStats.Num(); ++Index)
{
	FJsonObject Stat = FoliageStats[Index];
	FString TypeName = Stat.GetStringField("foliageTypeName");
	int32 InstanceCount = int32(Stat.GetNumberField("instanceCount"));
	float64 EndCullDist = Stat.GetNumberField("endCullDistance");
	bool bCastDynamicShadow = Stat.GetBoolField("castDynamicShadow");
	TotalInstances += InstanceCount;

	if (InstanceCount > 0 && EndCullDist <= 0.0)
	{
		FJsonObject Item;
		Item.SetStringField("foliageType", TypeName);
		Item.SetNumberField("instanceCount", InstanceCount);
		UnculledTypes.AddObject(Item);
	}

	if (InstanceCount >= HighDensityInstanceThreshold && bCastDynamicShadow && (TypeName.Contains("Grass") || TypeName.Contains("Fern") || TypeName.Contains("Flower")))
	{
		FJsonObject ShadowItem;
		ShadowItem.SetStringField("foliageType", TypeName);
		ShadowItem.SetNumberField("instanceCount", InstanceCount);
		ShadowItem.SetNumberField("endCullDistance", EndCullDist);
		DenseShadowCasters.AddObject(ShadowItem);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("foliageTypeCount", FoliageStats.Num());
Report.SetNumberField("totalFoliageInstances", TotalInstances);
Report.SetNumberField("unculledTypeCount", UnculledTypes.Num());
Report.SetNumberField("denseGroundcoverShadowCasters", DenseShadowCasters.Num());
Report.SetArrayField("unculledTypes", UnculledTypes);
Report.SetArrayField("denseShadowCasters", DenseShadowCasters);

if (UnculledTypes.Num() > 0 || DenseShadowCasters.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Foliage audit found {} unculled foliage types and {} dense groundcover shadow casters.", UnculledTypes.Num(), DenseShadowCasters.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} foliage types totaling {} instances with healthy culling and shadow flags.", FoliageStats.Num(), TotalInstances);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
