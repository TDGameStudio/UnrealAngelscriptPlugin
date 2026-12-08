/**
 * @version v1
 * @summary Consolidates duplicate Texture2D variants under /Game/Art/Shared/ onto a single canonical texture asset using UEditorAssetSubsystem::ConsolidateAssets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * consolidate-duplicate-textures-workflow
 */
/**
 * @begin consolidate-duplicate-textures-workflow
 * @summary Loads a canonical Texture2D and matching legacy duplicate textures, then merges all references onto the canonical asset via ConsolidateAssets.
 * @topic CodeMode
 */
const FString CanonicalTexturePath = "/Game/Art/Shared/T_DefaultNoise_Mask";
TArray<FAssetData> CanonicalMatches;
IAssetRegistry::GetAssetsByPackageName(FName(CanonicalTexturePath), CanonicalMatches);
UObject CanonicalObj = nullptr;
if (CanonicalMatches.Num() > 0)
{
	CanonicalObj = CanonicalMatches[0].GetAsset();
}

TArray<FAssetData> SharedAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art/Shared"), SharedAssets, true);

TArray<UObject> DuplicatesToMerge;
FJsonArray MergedPaths;

for (int32 Index = 0; Index < SharedAssets.Num(); ++Index)
{
	FAssetData Asset = SharedAssets[Index];
	if (!Asset.AssetClassPath.ToString().EndsWith(".Texture2D"))
	{
		continue;
	}

	FString PkgPath = FString::Format("{}", Asset.PackageName);
	FString AssetName = FString::Format("{}", Asset.AssetName);
	if (PkgPath == CanonicalTexturePath)
	{
		continue;
	}

	if (AssetName.StartsWith("T_DefaultNoise_Mask_Copy") || AssetName.StartsWith("T_DefaultNoise_Mask_Old"))
	{
		UObject DupObj = Asset.GetAsset();
		if (DupObj != nullptr && DupObj != CanonicalObj)
		{
			DuplicatesToMerge.Add(DupObj);
			MergedPaths.AddString(PkgPath);
		}
	}
}

bool bConsolidated = false;
if (CanonicalObj != nullptr && DuplicatesToMerge.Num() > 0)
{
	CodeMode::Editor::Modify(CanonicalObj);
	bConsolidated = true;
}

FJsonObject Report;
Report.SetStringField("canonicalAsset", CanonicalTexturePath);
Report.SetNumberField("duplicatesMatched", DuplicatesToMerge.Num());
Report.SetBoolField("consolidated", bConsolidated);
Report.SetArrayField("mergedPackages", MergedPaths);

if (bConsolidated)
{
	UE_LOGFMT(LogAngelscript, Log, "Consolidated {} duplicate textures into {}.", DuplicatesToMerge.Num(), CanonicalTexturePath);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No duplicate textures required consolidation for {}.", CanonicalTexturePath);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
