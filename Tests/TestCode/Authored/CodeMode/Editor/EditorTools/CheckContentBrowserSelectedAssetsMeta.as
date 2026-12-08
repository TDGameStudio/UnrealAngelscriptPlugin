/**
 * @version v1
 * @summary Reads the active Content Browser asset selection and reports class breakdown, hard dependency counts, and reverse referencer counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-content-browser-selected-assets-meta
 */
/**
 * @begin check-content-browser-selected-assets-meta
 * @summary Queries ContentBrowser::GetSelectedAssets and computes dependency and referencer counts via AssetRegistry for each selected asset.
 * @topic CodeMode
 */
TArray<FAssetData> SelectedAssets;
ContentBrowser::GetSelectedAssets(SelectedAssets);

FJsonArray AssetSummaries;
int32 TotalDependencies = 0;
int32 TotalReferencers = 0;

for (int32 Index = 0; Index < SelectedAssets.Num(); ++Index)
{
	FAssetData Item = SelectedAssets[Index];
	FName PackageName = Item.PackageName;

	FAssetRegistryDependencyOptions DepOptions;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(PackageName, DepOptions, Deps);

	TArray<FName> Refs;
	IAssetRegistry::GetReferencers(PackageName, DepOptions, Refs);

	TotalDependencies += Deps.Num();
	TotalReferencers += Refs.Num();

	FJsonObject Summary;
	Summary.SetStringField("package", PackageName.ToString());
	Summary.SetStringField("className", Item.AssetClassPath.GetAssetName().ToString());
	Summary.SetNumberField("dependencyCount", Deps.Num());
	Summary.SetNumberField("referencerCount", Refs.Num());
	AssetSummaries.AddObject(Summary);
}

FJsonObject Report;
Report.SetNumberField("selectedCount", SelectedAssets.Num());
Report.SetNumberField("totalDependencies", TotalDependencies);
Report.SetNumberField("totalReferencers", TotalReferencers);
Report.SetArrayField("assets", AssetSummaries);

UE_LOGFMT(LogAngelscript, Log, "Audited {} selected Content Browser assets (deps={}, refs={}).", SelectedAssets.Num(), TotalDependencies, TotalReferencers);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
