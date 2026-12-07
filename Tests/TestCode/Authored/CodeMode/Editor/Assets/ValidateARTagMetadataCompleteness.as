/**
 * @version v1
 * @summary Audit AssetRegistry tag metadata completeness on StaticMesh and Texture2D assets without loading them into memory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * validate-ar-tag-metadata-completeness
 */
/**
 * @begin validate-ar-tag-metadata-completeness
 * @summary Inspect LODs, Triangles, and Dimensions AssetRegistry tags on StaticMesh and Texture2D assets to flag stale metadata.
 * @topic CodeMode
 */
FTopLevelAssetPath StaticMeshPath("/Script/Engine.StaticMesh");
FTopLevelAssetPath TexturePath("/Script/Engine.Texture2D");

FARFilter Filter;
Filter.bRecursivePaths = true;
Filter.PackagePaths.Add(n"/Game");
Filter.ClassPaths.Add(StaticMeshPath);
Filter.ClassPaths.Add(TexturePath);

TArray<FAssetData> Assets;
IAssetRegistry::GetAssets(Filter, Assets, true);

FJsonArray IncompleteAssets;
int32 CompleteCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	bool bMissingTag = false;
	FString MissingTagName = "";

	if (Asset.AssetClassPath == StaticMeshPath)
	{
		FString LodTag = IAssetRegistry::GetAssetTagValue(Asset, n"LODs");
		FString TriTag = IAssetRegistry::GetAssetTagValue(Asset, n"Triangles");
		if (LodTag.IsEmpty())
		{
			bMissingTag = true;
			MissingTagName = "LODs";
		}
		else if (TriTag.IsEmpty())
		{
			bMissingTag = true;
			MissingTagName = "Triangles";
		}
	}
	else
	{
		FString DimTag = IAssetRegistry::GetAssetTagValue(Asset, n"Dimensions");
		if (DimTag.IsEmpty())
		{
			bMissingTag = true;
			MissingTagName = "Dimensions";
		}
	}

	if (bMissingTag)
	{
		FJsonObject Item;
		Item.SetStringField("objectPath", Asset.GetObjectPathString());
		Item.SetStringField("missingTag", MissingTagName);
		IncompleteAssets.AddObject(Item);
	}
	else
	{
		CompleteCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", Assets.Num());
Report.SetNumberField("completeMetadataCount", CompleteCount);
Report.SetNumberField("incompleteMetadataCount", IncompleteAssets.Num());
Report.SetArrayField("incompleteAssets", IncompleteAssets);

Log(f"AssetRegistry tag audit: {CompleteCount}/{Assets.Num()} assets contain required cooked metadata tags.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
