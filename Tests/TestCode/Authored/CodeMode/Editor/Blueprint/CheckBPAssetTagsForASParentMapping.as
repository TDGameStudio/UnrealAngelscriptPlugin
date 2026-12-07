/**
 * @version v1
 * @summary Builds a fast, load-free index of Blueprint assets parented to AngelScript classes using AssetRegistry metadata tags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-bp-asset-tags-for-as-parent-mapping
 */
/**
 * @begin check-bp-asset-tags-for-as-parent-mapping
 * @summary Queries ParentClass and NativeParentClass AssetRegistry tags on /Game/ Blueprints without loading packages into memory.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

FJsonArray ASParentedBlueprints;
int32 TotalBlueprintsScanned = 0;
int32 DirectASParentCount = 0;
int32 NativeASParentCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != n"Blueprint")
	{
		continue;
	}

	TotalBlueprintsScanned += 1;
	FString ParentClassTag;
	FString NativeParentTag;
	IAssetRegistry::GetAssetTagValue(Asset, n"ParentClass", ParentClassTag);
	IAssetRegistry::GetAssetTagValue(Asset, n"NativeParentClass", NativeParentTag);

	bool bDirectAS = ParentClassTag.Contains("/Script/Angelscript");
	bool bNativeAS = NativeParentTag.Contains("/Script/Angelscript");

	if (bDirectAS || bNativeAS)
	{
		if (bDirectAS)
		{
			DirectASParentCount += 1;
		}
		if (bNativeAS)
		{
			NativeASParentCount += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("blueprintPath", Asset.PackageName.ToString());
		Entry.SetStringField("parentClassTag", ParentClassTag);
		Entry.SetStringField("nativeParentClassTag", NativeParentTag);
		Entry.SetBoolField("directAngelScriptParent", bDirectAS);
		ASParentedBlueprints.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalBlueprintsScanned", TotalBlueprintsScanned);
Report.SetNumberField("asParentedCount", ASParentedBlueprints.Num());
Report.SetNumberField("directASParentCount", DirectASParentCount);
Report.SetNumberField("nativeASParentCount", NativeASParentCount);
Report.SetArrayField("asParentedBlueprints", ASParentedBlueprints);

Log(f"Tag-only scan of {TotalBlueprintsScanned} Blueprints found {ASParentedBlueprints.Num()} AngelScript-parented assets without loading packages.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
