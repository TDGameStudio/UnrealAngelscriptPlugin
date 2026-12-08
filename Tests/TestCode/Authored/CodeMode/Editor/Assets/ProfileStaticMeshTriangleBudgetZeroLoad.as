/**
 * @version v1
 * @summary Performs a zero-load AssetRegistry metadata audit of environment StaticMeshes to flag assets exceeding the 100k triangle budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * profile-static-mesh-triangle-budget-zero-load
 */
/**
 * @begin profile-static-mesh-triangle-budget-zero-load
 * @summary Reads the Triangles AssetRegistry tag on StaticMesh assets under /Game/Environment/ without loading UStaticMesh packages and reports budget overruns.
 * @topic CodeMode
 */
TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), MeshAssets, true);

const int32 MaxTriangleBudget = 100000;
int32 StaticMeshesScanned = 0;
int32 MissingTagCount = 0;
int32 MaxTrianglesSeen = 0;
FString HeaviestMeshPath = "";
FJsonArray OverBudgetMeshes;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	FAssetData Asset = MeshAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("StaticMesh"))
	{
		continue;
	}

	StaticMeshesScanned += 1;
	FString TriTag;
	if (!IAssetRegistry::GetAssetTagValue(Asset, FName("Triangles"), TriTag) || TriTag.IsEmpty())
	{
		MissingTagCount += 1;
		continue;
	}

	int32 TriCount = String::Conv_StringToInt(TriTag);
	if (TriCount > MaxTrianglesSeen)
	{
		MaxTrianglesSeen = TriCount;
		HeaviestMeshPath = FString::Format("{}", Asset.PackageName);
	}

	if (TriCount > MaxTriangleBudget)
	{
		FJsonObject Offender;
		Offender.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Offender.SetStringField("assetName", FString::Format("{}", Asset.AssetName));
		Offender.SetNumberField("triangles", TriCount);
		Offender.SetNumberField("overBudgetBy", TriCount - MaxTriangleBudget);
		OverBudgetMeshes.AddObject(Offender);
	}
}

FJsonObject Report;
Report.SetNumberField("triangleBudget", MaxTriangleBudget);
Report.SetNumberField("staticMeshesScanned", StaticMeshesScanned);
Report.SetNumberField("missingTriangleTag", MissingTagCount);
Report.SetNumberField("maxTrianglesSeen", MaxTrianglesSeen);
Report.SetStringField("heaviestMesh", HeaviestMeshPath);
Report.SetNumberField("overBudgetCount", OverBudgetMeshes.Num());
Report.SetArrayField("overBudgetMeshes", OverBudgetMeshes);

if (OverBudgetMeshes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Zero-load mesh audit found {} environment meshes exceeding {} triangles.", OverBudgetMeshes.Num(), MaxTriangleBudget);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Zero-load mesh audit passed for {} environment meshes (max {} tris).", StaticMeshesScanned, MaxTrianglesSeen);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
