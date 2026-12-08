/**
 * @version v1
 * @summary Refreshes stale Material and MaterialInstanceConstant thumbnails using consistent shader-ball or plane preview primitives.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * batch-rerender-material-and-instance-thumbnails
 */
/**
 * @begin batch-rerender-material-and-instance-thumbnails
 * @summary Updates USceneThumbnailInfoWithPrimitive preview shape on Material assets and re-caches thumbnails after shader changes.
 * @topic CodeMode
 */
FName MaterialFolder = FName("/Game/Materials/Environment");
int32 ThumbnailSize = 256;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(MaterialFolder, Assets, true);

int32 RefreshedMaterials = 0;
int32 RefreshedInstances = 0;
int32 SkippedUncompiled = 0;
FJsonArray RefreshedList;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	FString ClassName = FString::Format("{}", Assets[Idx].AssetClassPath.AssetName);
	if (ClassName != "Material" && ClassName != "MaterialInstanceConstant")
	{
		continue;
	}

	UMaterialInterface Mat = Cast<UMaterialInterface>(Assets[Idx].GetAsset());
	if (Mat == nullptr)
	{
		continue;
	}

	if (!Mat.IsComplete())
	{
		SkippedUncompiled += 1;
		continue;
	}

	bool bIsDecalOrUI = Mat.GetMaterial() != nullptr
		&& (Mat.GetMaterial().MaterialDomain == EMaterialDomain::MD_DeferredDecal
			|| Mat.GetMaterial().MaterialDomain == EMaterialDomain::MD_UI);

	EThumbnailPrimType DesiredPrim = bIsDecalOrUI ? EThumbnailPrimType::TPT_Plane : EThumbnailPrimType::TPT_Sphere;
	ThumbnailTools::SetMaterialThumbnailPrimitiveType(Mat, DesiredPrim);

	if (ThumbnailTools::RenderAndCacheThumbnail(Mat, ThumbnailSize, ThumbnailSize))
	{
		if (ClassName == "Material")
		{
			RefreshedMaterials += 1;
		}
		else
		{
			RefreshedInstances += 1;
		}
		FJsonObject Entry;
		Entry.SetStringField("packageName", FString::Format("{}", Assets[Idx].PackageName));
		Entry.SetStringField("assetClass", ClassName);
		Entry.SetStringField("primitiveShape", bIsDecalOrUI ? "Plane" : "Sphere");
		RefreshedList.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("materialFolder", FString::Format("{}", MaterialFolder));
Report.SetNumberField("refreshedMaterials", RefreshedMaterials);
Report.SetNumberField("refreshedMaterialInstances", RefreshedInstances);
Report.SetNumberField("skippedUncompiled", SkippedUncompiled);
Report.SetArrayField("refreshedAssets", RefreshedList);

UE_LOGFMT(LogAngelscript, Log, "Material thumbnail refresh complete: {} Materials and {} MaterialInstances updated ({} skipped).", RefreshedMaterials, RefreshedInstances, SkippedUncompiled);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
