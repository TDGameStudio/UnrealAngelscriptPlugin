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
Filter.PackagePaths.Add(FName("/Game"));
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
	FString PkgPath = FString::Format("{}", Asset.PackagePath);
	if (PkgPath.StartsWith("/Game/Developers"))
	{
		continue;
	}

	FString Name = FString::Format("{}", Asset.AssetName);
	bool bIsStatic = Asset.AssetClassPath == StaticMeshClass;
	bool bValid = bIsStatic ? Name.StartsWith("SM_") : (Name.StartsWith("SK_") || Name.StartsWith("SKM_"));

	if (bValid)
	{
		CompliantCount += 1;
	}
	else
	{
		FString Suggested = FString::Format("SK_{}", Name);
		FString MeshTypeLabel = "SkeletalMesh";
		if (bIsStatic)
		{
			Suggested = FString::Format("SM_{}", Name);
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
	UE_LOGFMT(LogAngelscript, Warning, "Found {} mesh assets violating SM_/SK_ naming conventions.", Violations.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Mesh prefix audit checked {} meshes.", CompliantCount + Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
