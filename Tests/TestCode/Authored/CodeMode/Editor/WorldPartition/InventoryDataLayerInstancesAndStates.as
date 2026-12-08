/**
 * @version v1
 * @summary Inventories all DataLayer assets in AssetRegistry and DataLayer tag groups present in the current world.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inventory-data-layer-instances-and-states
 */
/**
 * @begin inventory-data-layer-instances-and-states
 * @summary Enumerates DataLayerAsset packages via AssetRegistry and aggregates DataLayer:* actor tags across the loaded world.
 * @topic CodeMode
 */
TArray<FAssetData> DataLayerAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataLayerAsset")), DataLayerAssets);

FJsonArray AssetEntries;
for (int32 Index = 0; Index < DataLayerAssets.Num(); ++Index)
{
	FJsonObject Entry;
	Entry.SetStringField("assetName", DataLayerAssets[Index].AssetName.ToString());
	Entry.SetStringField("packageName", DataLayerAssets[Index].PackageName.ToString());
	AssetEntries.AddObject(Entry);
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);
TMap<FString, int32> TagLayerCounts;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}
	for (int32 TagIdx = 0; TagIdx < Actor.Tags.Num(); ++TagIdx)
	{
		FString TagStr = Actor.Tags[TagIdx].ToString();
		if (TagStr.StartsWith("DataLayer:"))
		{
			int32 Prev = 0;
			TagLayerCounts.Find(TagStr, Prev);
			TagLayerCounts.Add(TagStr, Prev + 1);
		}
	}
}

FJsonObject TagCountsJson;
TArray<FString> LayerKeys;
TagLayerCounts.GetKeys(LayerKeys);
for (int32 KeyIdx = 0; KeyIdx < LayerKeys.Num(); ++KeyIdx)
{
	int32 Count = 0;
	if (TagLayerCounts.Find(LayerKeys[KeyIdx], Count))
	{
		TagCountsJson.SetNumberField(LayerKeys[KeyIdx], Count);
	}
}

FJsonObject Report;
Report.SetNumberField("dataLayerAssetCount", DataLayerAssets.Num());
Report.SetNumberField("activeTagLayerCount", LayerKeys.Num());
Report.SetArrayField("dataLayerAssets", AssetEntries);
Report.SetObjectField("tagLayerActorCounts", TagCountsJson);

UE_LOGFMT(LogAngelscript, Log, "Inventoried {} DataLayer assets and {} active DataLayer tag groups.", DataLayerAssets.Num(), LayerKeys.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
