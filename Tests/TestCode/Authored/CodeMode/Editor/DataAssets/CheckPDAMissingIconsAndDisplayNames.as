/**
 * @version v1
 * @summary Audits UPrimaryDataAsset instances via FProperty reflection for empty DisplayName FText fields and unassigned icon textures.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * check-pda-missing-icons-and-display-names
 */
/**
 * @begin check-pda-missing-icons-and-display-names
 * @summary Inspects DisplayName and Icon soft texture properties across /Game UPrimaryDataAsset assets to flag incomplete designer entries.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray IncompleteAssets;
int32 ScannedPrimaryAssets = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UObject Loaded = Assets[Index].GetAsset();
	UPrimaryDataAsset PrimaryAsset = Cast<UPrimaryDataAsset>(Loaded);
	if (PrimaryAsset == nullptr)
	{
		continue;
	}

	ScannedPrimaryAssets += 1;

	FString DisplayNameText;
	bool bHasDisplayNameProp = CodeMode::Reflection::GetPropertyText(PrimaryAsset, "DisplayName", DisplayNameText);
	bool bMissingDisplayName = bHasDisplayNameProp && DisplayNameText.TrimStartAndEnd().IsEmpty();

	FString IconText;
	bool bHasIconProp = CodeMode::Reflection::GetPropertyText(PrimaryAsset, "Icon", IconText);
	bool bMissingIcon = bHasIconProp && (IconText.IsEmpty() || IconText == "None");

	if (bMissingDisplayName || bMissingIcon)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", PrimaryAsset.GetPathName());
		Entry.SetStringField("className", PrimaryAsset.GetClass().GetName());
		Entry.SetBoolField("missingDisplayName", bMissingDisplayName);
		Entry.SetBoolField("missingIcon", bMissingIcon);
		IncompleteAssets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPrimaryAssets", ScannedPrimaryAssets);
Report.SetNumberField("incompleteAssetCount", IncompleteAssets.Num());
Report.SetArrayField("incompleteAssets", IncompleteAssets);

if (IncompleteAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UPrimaryDataAsset instances missing DisplayName or Icon out of {} scanned.", IncompleteAssets.Num(), ScannedPrimaryAssets);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UPrimaryDataAsset instances have valid DisplayName and Icon fields.", ScannedPrimaryAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
