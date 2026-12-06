/**
 * @version v1
 * @summary Consolidates duplicate Texture2D variants under /Game/Art/Shared/ onto a single canonical texture asset using UEditorAssetSubsystem::ConsolidateAssets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * consolidate-duplicate-textures-workflow
 */
/**
 * @begin consolidate-duplicate-textures-workflow
 * @summary Loads a canonical Texture2D and matching legacy duplicate textures, then merges all references onto the canonical asset via ConsolidateAssets.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for texture consolidation.");
}

const FString CanonicalTexturePath = "/Game/Art/Shared/T_DefaultNoise_Mask";
UObject CanonicalObj = AssetSubsys.LoadAsset(CanonicalTexturePath);
if (CanonicalObj == nullptr)
{
	Throw(f"Canonical texture asset not found: {CanonicalTexturePath}");
}

TArray<FAssetData> SharedAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Art/Shared", SharedAssets, true);

TArray<UObject> DuplicatesToMerge;
FJsonArray MergedPaths;

for (int32 Index = 0; Index < SharedAssets.Num(); ++Index)
{
	FAssetData Asset = SharedAssets[Index];
	if (Asset.AssetClassPath.AssetName != n"Texture2D")
	{
		continue;
	}

	FString PkgPath = f"{Asset.PackageName}";
	FString AssetName = f"{Asset.AssetName}";
	if (PkgPath == CanonicalTexturePath)
	{
		continue;
	}

	if (AssetName.StartsWith("T_DefaultNoise_Mask_Copy") || AssetName.StartsWith("T_DefaultNoise_Mask_Old"))
	{
		UObject DupObj = AssetSubsys.LoadAsset(PkgPath);
		if (DupObj != nullptr && DupObj != CanonicalObj)
		{
			DuplicatesToMerge.Add(DupObj);
			MergedPaths.AddString(PkgPath);
		}
	}
}

bool bConsolidated = false;
if (DuplicatesToMerge.Num() > 0)
{
	bConsolidated = AssetSubsys.ConsolidateAssets(CanonicalObj, DuplicatesToMerge);
	if (bConsolidated)
	{
		AssetSubsys.SaveAsset(CanonicalTexturePath, true);
	}
}

FJsonObject Report;
Report.SetStringField("canonicalAsset", CanonicalTexturePath);
Report.SetNumberField("duplicatesMatched", DuplicatesToMerge.Num());
Report.SetBoolField("consolidated", bConsolidated);
Report.SetArrayField("mergedPackages", MergedPaths);

if (bConsolidated)
{
	Log(f"Consolidated {DuplicatesToMerge.Num()} duplicate textures into {CanonicalTexturePath}.");
}
else
{
	Log(f"No duplicate textures required consolidation for {CanonicalTexturePath}.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
