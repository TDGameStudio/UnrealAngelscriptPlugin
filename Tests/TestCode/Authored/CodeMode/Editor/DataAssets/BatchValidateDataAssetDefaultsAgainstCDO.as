/**
 * @version v1
 * @summary Diffs every UDataAsset instance against its class CDO via Reflection::DiffAgainstArchetype to detect unconfigured placeholder assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * batch-validate-data-asset-defaults-against-cdo
 */
/**
 * @begin batch-validate-data-asset-defaults-against-cdo
 * @summary Compares UDataAsset properties against their archetype CDO to surface assets that have zero customized fields.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Data", Assets, true);

FJsonArray UnconfiguredAssets;
int32 ScannedDataAssets = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UDataAsset DataAsset = Cast<UDataAsset>(Assets[Index].GetAsset());
	if (DataAsset == nullptr)
	{
		continue;
	}

	ScannedDataAssets += 1;
	TArray<FPropertyDiffEntry> Diffs;
	Reflection::DiffAgainstArchetype(DataAsset, Diffs);

	if (Diffs.Num() == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", DataAsset.GetPathName());
		Entry.SetStringField("className", DataAsset.GetClass().GetName());
		UnconfiguredAssets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedDataAssets", ScannedDataAssets);
Report.SetNumberField("unconfiguredDefaultAssetCount", UnconfiguredAssets.Num());
Report.SetArrayField("unconfiguredAssets", UnconfiguredAssets);

if (UnconfiguredAssets.Num() > 0)
{
	Warning(f"Found {UnconfiguredAssets.Num()} UDataAsset instances with zero property overrides vs their class CDO.");
}
else
{
	Log(f"All {ScannedDataAssets} UDataAsset instances contain deliberate property customizations.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
