/**
 * @version v1
 * @summary Consolidates deprecated MF_Legacy_RimLight MaterialFunction variants onto the canonical MF_Core_RimLight asset via UEditorAssetSubsystem::ConsolidateAssets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * consolidate-legacy-material-function-variants
 */
/**
 * @begin consolidate-legacy-material-function-variants
 * @summary Locates legacy MaterialFunction copies under /Game/Materials/Functions/, merges all graph references onto MF_Core_RimLight, and saves the canonical package.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for MaterialFunction consolidation.");
}

const FString CanonicalFnPath = "/Game/Materials/Functions/MF_Core_RimLight";
UObject CanonicalFn = AssetSubsys.LoadAsset(CanonicalFnPath);
if (CanonicalFn == nullptr)
{
	Throw(f"Canonical MaterialFunction missing: {CanonicalFnPath}");
}

TArray<FAssetData> FunctionAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials/Functions", FunctionAssets, true);

TArray<UObject> LegacyVariants;
FJsonArray ConsolidatedPaths;

for (int32 Index = 0; Index < FunctionAssets.Num(); ++Index)
{
	FAssetData Asset = FunctionAssets[Index];
	if (Asset.AssetClassPath.AssetName != n"MaterialFunction")
	{
		continue;
	}

	FString PkgPath = f"{Asset.PackageName}";
	FString AssetName = f"{Asset.AssetName}";
	if (PkgPath == CanonicalFnPath)
	{
		continue;
	}

	if (AssetName.StartsWith("MF_Legacy_RimLight"))
	{
		UObject LegacyObj = AssetSubsys.LoadAsset(PkgPath);
		if (LegacyObj != nullptr && LegacyObj != CanonicalFn)
		{
			LegacyVariants.Add(LegacyObj);
			ConsolidatedPaths.AddString(PkgPath);
		}
	}
}

bool bMerged = false;
if (LegacyVariants.Num() > 0)
{
	bMerged = AssetSubsys.ConsolidateAssets(CanonicalFn, LegacyVariants);
	if (bMerged)
	{
		AssetSubsys.SaveAsset(CanonicalFnPath, true);
	}
}

FJsonObject Report;
Report.SetStringField("canonicalFunction", CanonicalFnPath);
Report.SetNumberField("legacyVariantsFound", LegacyVariants.Num());
Report.SetBoolField("consolidationSucceeded", bMerged);
Report.SetArrayField("consolidatedPackages", ConsolidatedPaths);

if (bMerged)
{
	Log(f"Consolidated {LegacyVariants.Num()} legacy RimLight MaterialFunctions onto {CanonicalFnPath}.");
}
else
{
	Log(f"No legacy RimLight MaterialFunction variants required consolidation.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
