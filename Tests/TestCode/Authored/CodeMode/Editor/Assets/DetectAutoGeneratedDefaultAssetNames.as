/**
 * @version v1
 * @summary Detect temporary, unrenamed, or copy-suffixed assets such as NewBlueprint, NewMaterial, Untitled, Temp_, or _Copy left in production folders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * detect-auto-generated-default-asset-names
 */
/**
 * @begin detect-auto-generated-default-asset-names
 * @summary Scan /Game outside /Game/Developers for default Unreal creation names and temporary scratch prefixes.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true, true);

TArray<FString> BannedTokens;
BannedTokens.Add("NewBlueprint");
BannedTokens.Add("NewMaterial");
BannedTokens.Add("NewDataTable");
BannedTokens.Add("NewWidgetBlueprint");
BannedTokens.Add("Untitled");
BannedTokens.Add("_Copy");
BannedTokens.Add("Temp_");
BannedTokens.Add("Test_");
BannedTokens.Add("WIP_");

FJsonArray FlaggedAssets;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	FString PkgPath = FString::Format("{}", Asset.PackagePath);
	if (PkgPath.StartsWith("/Game/Developers"))
	{
		continue;
	}

	FString AssetName = FString::Format("{}", Asset.AssetName);
	for (int32 TokIdx = 0; TokIdx < BannedTokens.Num(); ++TokIdx)
	{
		if (AssetName.Contains(BannedTokens[TokIdx]))
		{
			FJsonObject Entry;
			Entry.SetStringField("objectPath", Asset.GetObjectPathString());
			Entry.SetStringField("matchedToken", BannedTokens[TokIdx]);
			FlaggedAssets.AddObject(Entry);
			break;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedProductionAssets", AllAssets.Num());
Report.SetNumberField("flaggedDefaultOrTempCount", FlaggedAssets.Num());
Report.SetArrayField("flaggedAssets", FlaggedAssets);

if (FlaggedAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} unrenamed default or temporary assets in production folders.", FlaggedAssets.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Default/temp asset name scan complete across {} assets.", AllAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
