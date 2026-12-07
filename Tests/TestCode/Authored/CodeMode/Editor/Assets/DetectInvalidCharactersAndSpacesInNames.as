/**
 * @version v1
 * @summary Scan /Game asset names and folder paths for illegal spaces, hyphens, double underscores, or punctuation that break scripts and cook pipelines.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * detect-invalid-characters-and-spaces-in-names
 */
/**
 * @begin detect-invalid-characters-and-spaces-in-names
 * @summary Inspect all /Game assets for whitespace, hyphens, double underscores, or leading/trailing underscores in asset and folder names.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(n"/Game", AllAssets, true, true);

FJsonArray SpaceViolations;
FJsonArray SymbolViolations;
FJsonArray DoubleUnderscoreViolations;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	FString AssetName = f"{Asset.AssetName}";
	FString PackagePath = f"{Asset.PackagePath}";
	FString FullObjectPath = Asset.GetObjectPathString();

	if (AssetName.Contains(" ") || PackagePath.Contains(" "))
	{
		SpaceViolations.AddString(FullObjectPath);
	}
	if (AssetName.Contains("-") || AssetName.Contains(".") || AssetName.Contains("#") || AssetName.Contains("&") || AssetName.Contains("(") || AssetName.Contains(")"))
	{
		SymbolViolations.AddString(FullObjectPath);
	}
	if (AssetName.Contains("__") || AssetName.StartsWith("_") || AssetName.EndsWith("_"))
	{
		DoubleUnderscoreViolations.AddString(FullObjectPath);
	}
}

int32 TotalIssues = SpaceViolations.Num() + SymbolViolations.Num() + DoubleUnderscoreViolations.Num();

FJsonObject Report;
Report.SetNumberField("scannedAssets", AllAssets.Num());
Report.SetNumberField("totalIssues", TotalIssues);
Report.SetArrayField("spaceViolations", SpaceViolations);
Report.SetArrayField("symbolViolations", SymbolViolations);
Report.SetArrayField("underscoreViolations", DoubleUnderscoreViolations);

if (TotalIssues > 0)
{
	Warning(f"Character hygiene check flagged {TotalIssues} naming issues across {AllAssets.Num()} assets.");
}
Log(f"Completed asset character hygiene scan for {AllAssets.Num()} assets.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
