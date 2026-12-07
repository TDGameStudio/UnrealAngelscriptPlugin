/**
 * @version v1
 * @summary Validate StaticMesh (SM_) and SkeletalMesh (SK_ / SKM_) naming prefixes across /Game and emit suggested renames for violations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-static-and-skeletal-mesh-prefixes
 */
/**
 * @begin check-static-and-skeletal-mesh-prefixes
 * @summary Query StaticMesh and SkeletalMesh assets under /Game and flag assets missing SM_, SK_, or SKM_ prefixes.
 * @topic CodeMode
 */
FARFilter Filter;
Filter.bRecursivePaths = true;
Filter.PackagePaths.Add(n"/Game");
Filter.ClassPaths.Add(FTopLevelAssetPath("/Script/Engine.StaticMesh"));
Filter.ClassPaths.Add(FTopLevelAssetPath("/Script/Engine.SkeletalMesh"));

TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssets(Filter, MeshAssets, true);

FTopLevelAssetPath StaticMeshClass("/Script/Engine.StaticMesh");
FJsonArray Violations;
int32 CompliantCount = 0;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	FAssetData Asset = MeshAssets[Index];
	FString PkgPath = f"{Asset.PackagePath}";
	if (PkgPath.StartsWith("/Game/Developers"))
	{
		continue;
	}

	FString Name = f"{Asset.AssetName}";
	bool bIsStatic = Asset.AssetClassPath == StaticMeshClass;
	bool bValid = bIsStatic ? Name.StartsWith("SM_") : (Name.StartsWith("SK_") || Name.StartsWith("SKM_"));

	if (bValid)
	{
		CompliantCount += 1;
	}
	else
	{
		FString Suggested = f"SK_{Name}";
		FString MeshTypeLabel = "SkeletalMesh";
		if (bIsStatic)
		{
			Suggested = f"SM_{Name}";
			MeshTypeLabel = "StaticMesh";
		}
		FJsonObject Item;
		Item.SetStringField("objectPath", Asset.GetObjectPathString());
		Item.SetStringField("meshType", MeshTypeLabel);
		Item.SetStringField("suggestedName", Suggested);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("compliantMeshes", CompliantCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	Warning(f"Found {Violations.Num()} mesh assets violating SM_/SK_ naming conventions.");
}
Log(f"Mesh prefix audit checked {CompliantCount + Violations.Num()} meshes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
