/**
 * @version v1
 * @summary Performs a zero-load AssetRegistry tag audit to flag high-polygon StaticMeshes that lack generated LOD levels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-static-mesh-lod-coverage-zero-load
 */
/**
 * @begin check-static-mesh-lod-coverage-zero-load
 * @summary Inspects LODs and Triangles AssetRegistry tags across StaticMesh assets under /Game/ to find dense meshes with only a single LOD.
 * @topic CodeMode
 */
TArray<FAssetData> AllStaticMeshes;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("StaticMesh")), AllStaticMeshes);

const int32 DenseTriThreshold = 10000;
int32 GameMeshesChecked = 0;
int32 DenseMeshesFound = 0;
FJsonArray MissingLodMeshes;

for (int32 Index = 0; Index < AllStaticMeshes.Num(); ++Index)
{
	FAssetData Asset = AllStaticMeshes[Index];
	FString PkgPath = FString::Format("{}", Asset.PackageName);
	if (!PkgPath.StartsWith("/Game/"))
	{
		continue;
	}

	GameMeshesChecked += 1;

	FString TriStr;
	FString LodStr;
	if (!IAssetRegistry::GetAssetTagValue(Asset, FName("Triangles"), TriStr) || !IAssetRegistry::GetAssetTagValue(Asset, FName("LODs"), LodStr))
	{
		continue;
	}

	int32 TriCount = String::Conv_StringToInt(TriStr);
	int32 LodCount = String::Conv_StringToInt(LodStr);
	if (TriCount >= DenseTriThreshold)
	{
		DenseMeshesFound += 1;
		if (LodCount <= 1)
		{
			FJsonObject Item;
			Item.SetStringField("packageName", PkgPath);
			Item.SetNumberField("triangles", TriCount);
			Item.SetNumberField("lodCount", LodCount);
			MissingLodMeshes.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("denseTriThreshold", DenseTriThreshold);
Report.SetNumberField("gameMeshesChecked", GameMeshesChecked);
Report.SetNumberField("denseMeshesFound", DenseMeshesFound);
Report.SetNumberField("missingLodCount", MissingLodMeshes.Num());
Report.SetArrayField("missingLodMeshes", MissingLodMeshes);

if (MissingLodMeshes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} high-poly StaticMeshes (>={} tris) with <= 1 LOD.", MissingLodMeshes.Num(), DenseTriThreshold);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} dense StaticMeshes have multi-LOD coverage.", DenseMeshesFound);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
