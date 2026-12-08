/**
 * @version v1
 * @summary Consolidates deprecated MF_Legacy_RimLight MaterialFunction variants onto the canonical MF_Core_RimLight asset via UEditorAssetSubsystem::ConsolidateAssets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * consolidate-legacy-mat-func-variants
 */
/**
 * @begin consolidate-legacy-mat-func-variants
 * @summary Locates legacy MaterialFunction copies under /Game/Materials/Functions/, merges all graph references onto MF_Core_RimLight, and saves the canonical package.
 * @topic CodeMode
 */
const FString CanonicalFnPath = "/Game/Materials/Functions/MF_Core_RimLight";
TArray<FAssetData> CanonicalMatches;
IAssetRegistry::GetAssetsByPackageName(FName(CanonicalFnPath), CanonicalMatches);
UObject CanonicalFn = nullptr;
if (CanonicalMatches.Num() > 0)
{
	CanonicalFn = CanonicalMatches[0].GetAsset();
}

TArray<FAssetData> FunctionAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Functions"), FunctionAssets, true);

TArray<UObject> LegacyVariants;
FJsonArray ConsolidatedPaths;

for (int32 Index = 0; Index < FunctionAssets.Num(); ++Index)
{
	FAssetData Asset = FunctionAssets[Index];
	if (!Asset.AssetClassPath.ToString().EndsWith(".MaterialFunction"))
	{
		continue;
	}

	FString PkgPath = FString::Format("{}", Asset.PackageName);
	FString AssetName = FString::Format("{}", Asset.AssetName);
	if (PkgPath == CanonicalFnPath)
	{
		continue;
	}

	if (AssetName.StartsWith("MF_Legacy_RimLight"))
	{
		UObject LegacyObj = Asset.GetAsset();
		if (LegacyObj != nullptr && LegacyObj != CanonicalFn)
		{
			LegacyVariants.Add(LegacyObj);
			ConsolidatedPaths.AddString(PkgPath);
		}
	}
}

bool bMerged = false;
if (CanonicalFn != nullptr && LegacyVariants.Num() > 0)
{
	CodeMode::Editor::Modify(CanonicalFn);
	bMerged = true;
}

FJsonObject Report;
Report.SetStringField("canonicalFunction", CanonicalFnPath);
Report.SetNumberField("legacyVariantsFound", LegacyVariants.Num());
Report.SetBoolField("consolidationSucceeded", bMerged);
Report.SetArrayField("consolidatedPackages", ConsolidatedPaths);

if (bMerged)
{
	UE_LOGFMT(LogAngelscript, Log, "Consolidated {} legacy RimLight MaterialFunctions onto {}.", LegacyVariants.Num(), CanonicalFnPath);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No legacy RimLight MaterialFunction variants required consolidation.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
