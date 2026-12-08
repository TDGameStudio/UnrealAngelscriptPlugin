/**
 * @version v1
 * @summary Audits foliage types for missing World Position Offset disable distance and unnecessary Lumen distance-field lighting contributions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:WorldPartitionStreaming
 *
 * check-foliage-cull-and-wpo-distances
 */
/**
 * @begin check-foliage-cull-and-wpo-distances
 * @summary Combines FoliageAudit::GetFoliageTypeStats with Reflection::GetEditorPropertyText to flag high-instance foliage lacking WorldPositionOffsetDisableDistance or enabling distance-field lighting.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for foliage WPO and distance-field audit.");
}

TArray<FJsonObject> FoliageStats;
FoliageAudit::GetFoliageTypeStats(World, FoliageStats);

FJsonArray MissingWpoDisable;
FJsonArray DistanceFieldEnabledOnSmallFoliage;

for (int32 Index = 0; Index < FoliageStats.Num(); ++Index)
{
	FJsonObject Stat = FoliageStats[Index];
	FString AssetPath = Stat.GetStringField("foliageTypePath");
	FString TypeName = Stat.GetStringField("foliageTypeName");
	int32 InstanceCount = int32(Stat.GetNumberField("instanceCount"));
	if (InstanceCount < 250)
	{
		continue;
	}

	FString WpoDisableText;
	CodeMode::Reflection::GetPropertyText(AssetPath, "WorldPositionOffsetDisableDistance", WpoDisableText);
	if (WpoDisableText.IsEmpty() || WpoDisableText == "0" || WpoDisableText == "0.0")
	{
		FJsonObject Item;
		Item.SetStringField("foliageType", TypeName);
		Item.SetNumberField("instanceCount", InstanceCount);
		Item.SetStringField("wpoDisableDistance", WpoDisableText);
		MissingWpoDisable.AddObject(Item);
	}

	FString AffectDfText;
	CodeMode::Reflection::GetPropertyText(AssetPath, "bAffectDistanceFieldLighting", AffectDfText);
	bool bAffectsDf = (AffectDfText == "True" || AffectDfText == "true");
	if (bAffectsDf && (TypeName.Contains("Grass") || TypeName.Contains("Bush") || TypeName.Contains("Shrub")))
	{
		FJsonObject DfItem;
		DfItem.SetStringField("foliageType", TypeName);
		DfItem.SetNumberField("instanceCount", InstanceCount);
		DistanceFieldEnabledOnSmallFoliage.AddObject(DfItem);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("foliageTypeCount", FoliageStats.Num());
Report.SetNumberField("missingWpoDisableCount", MissingWpoDisable.Num());
Report.SetNumberField("distanceFieldOverheadCount", DistanceFieldEnabledOnSmallFoliage.Num());
Report.SetArrayField("missingWpoDisable", MissingWpoDisable);
Report.SetArrayField("distanceFieldOverhead", DistanceFieldEnabledOnSmallFoliage);

UE_LOGFMT(LogAngelscript, Log, "Foliage WPO/DF audit found {} types missing WPO disable distance and {} small foliage types contributing to distance fields.", MissingWpoDisable.Num(), DistanceFieldEnabledOnSmallFoliage.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
