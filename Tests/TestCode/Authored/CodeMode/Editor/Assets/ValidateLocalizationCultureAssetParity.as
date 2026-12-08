/**
 * @version v1
 * @summary Compares localized asset folders under /Game/L10N/ against the English source baseline to detect missing Japanese and Simplified Chinese asset counterparts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * validate-localization-culture-asset-parity
 */
/**
 * @begin validate-localization-culture-asset-parity
 * @summary Inventories relative asset paths under /Game/L10N/en/ and verifies matching localized packages exist under /Game/L10N/ja/ and /Game/L10N/zh-Hans/.
 * @topic CodeMode
 */
const FString SourcePrefix = "/Game/L10N/en/";
TArray<FAssetData> EnAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/L10N/en"), EnAssets, true);

TArray<FString> TargetCultures;
TargetCultures.Add("ja");
TargetCultures.Add("zh-Hans");

TSet<FString> CheckedRelativePaths;
FJsonArray MissingCounterparts;

for (int32 Index = 0; Index < EnAssets.Num(); ++Index)
{
	FString EnPkg = FString::Format("{}", EnAssets[Index].PackageName);
	if (!EnPkg.StartsWith(SourcePrefix))
	{
		continue;
	}

	FString RelPath = EnPkg.RightChop(SourcePrefix.Len());
	if (CheckedRelativePaths.Contains(RelPath))
	{
		continue;
	}
	CheckedRelativePaths.Add(RelPath);

	for (int32 CultIdx = 0; CultIdx < TargetCultures.Num(); ++CultIdx)
	{
		FString Culture = TargetCultures[CultIdx];
		FString ExpectedPkg = FString::Format("/Game/L10N/{}/{}", Culture, RelPath);
		TArray<FAssetData> FoundCounterparts;
		IAssetRegistry::GetAssetsByPackageName(FName(ExpectedPkg), FoundCounterparts);
		if (FoundCounterparts.Num() == 0)
		{
			FJsonObject Missing;
			Missing.SetStringField("sourceEnPackage", EnPkg);
			Missing.SetStringField("targetCulture", Culture);
			Missing.SetStringField("missingPackage", ExpectedPkg);
			MissingCounterparts.AddObject(Missing);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("englishBaselineAssets", CheckedRelativePaths.Num());
Report.SetNumberField("targetCulturesChecked", TargetCultures.Num());
Report.SetNumberField("missingCounterpartCount", MissingCounterparts.Num());
Report.SetArrayField("missingCounterparts", MissingCounterparts);

if (MissingCounterparts.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Localization parity audit found {} missing localized asset counterparts across ja and zh-Hans.", MissingCounterparts.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified 100% localized asset parity for {} baseline assets across ja and zh-Hans.", CheckedRelativePaths.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
