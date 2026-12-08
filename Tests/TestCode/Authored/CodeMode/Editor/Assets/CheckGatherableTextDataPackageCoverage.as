/**
 * @version v1
 * @summary Inspects FPackageFileSummary::GatherableTextDataCount via FPackageReader across UI and Dialogue packages to catch assets saved without localization gather headers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LocalizationGather
 *
 * check-gatherable-text-data-package-coverage
 */
/**
 * @begin check-gatherable-text-data-package-coverage
 * @summary Scans /Game/UI and /Game/Dialogue package summaries via FPackageReader to flag WidgetBlueprints and Dialogue assets with zero serialized GatherableTextData entries.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);
TArray<FAssetData> DialogueAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Dialogue"), DialogueAssets, true);
Assets.Append(DialogueAssets);

TSet<FName> SeenPackages;
FJsonArray ZeroGatherPackages;
int32 PackagesWithTextData = 0;
int32 TotalGatherEntries = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FName ClassName = Assets[Index].AssetClassPath.AssetName;
	if (ClassName != FName("WidgetBlueprint") && ClassName != FName("DataTable") && ClassName != FName("DialogueWave"))
	{
		continue;
	}

	FName PackageName = Assets[Index].PackageName;
	if (SeenPackages.Contains(PackageName))
	{
		continue;
	}
	SeenPackages.Add(PackageName);

	FPackageReader Reader;
	if (!Reader.OpenPackageFile(PackageName))
	{
		continue;
	}

	FPackageFileSummary Summary = Reader.GetPackageFileSummary();
	if (Summary.GatherableTextDataCount > 0)
	{
		PackagesWithTextData += 1;
		TotalGatherEntries += Summary.GatherableTextDataCount;
	}
	else
	{
		FJsonObject Missing;
		Missing.SetStringField("packageName", FString::Format("{}", PackageName));
		Missing.SetStringField("assetClass", FString::Format("{}", ClassName));
		Missing.SetNumberField("gatherableTextDataOffset", Summary.GatherableTextDataOffset);
		ZeroGatherPackages.AddObject(Missing);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedLocalizationPackages", SeenPackages.Num());
Report.SetNumberField("packagesWithTextData", PackagesWithTextData);
Report.SetNumberField("totalGatherableEntries", TotalGatherEntries);
Report.SetNumberField("zeroGatherPackageCount", ZeroGatherPackages.Num());
Report.SetArrayField("zeroGatherPackages", ZeroGatherPackages);

if (ZeroGatherPackages.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UI/Dialogue packages with zero serialized GatherableTextData entries.", ZeroGatherPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UI/Dialogue packages contain valid GatherableTextData headers ({} entries).", PackagesWithTextData, TotalGatherEntries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
