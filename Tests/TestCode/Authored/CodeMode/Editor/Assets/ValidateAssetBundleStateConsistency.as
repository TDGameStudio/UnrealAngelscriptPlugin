/**
 * @version v1
 * @summary Audits AssetBundles metadata tags on Character and Weapon DataAssets to ensure every bundle name matches the project's approved bundle vocabulary.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * validate-asset-bundle-state-consistency
 */
/**
 * @begin validate-asset-bundle-state-consistency
 * @summary Parses AssetBundles tag values under /Game/Characters/ and /Game/Weapons/ and flags unknown or mistyped bundle state names.
 * @topic CodeMode
 */
TSet<FString> ApprovedBundles;
ApprovedBundles.Add("Client");
ApprovedBundles.Add("Server");
ApprovedBundles.Add("UI");
ApprovedBundles.Add("Equip");
ApprovedBundles.Add("Cinematic");
ApprovedBundles.Add("Audio");

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);
TArray<FAssetData> WeaponAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Weapons"), WeaponAssets, true);
Assets.Append(WeaponAssets);

int32 TaggedAssets = 0;
FJsonArray UnknownBundleEntries;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	FString BundlesRaw;
	if (!IAssetRegistry::GetAssetTagValue(Asset, FName("AssetBundles"), BundlesRaw) || BundlesRaw.IsEmpty())
	{
		continue;
	}

	TaggedAssets += 1;
	TArray<FString> Tokens;
	BundlesRaw.ParseIntoArray(Tokens, ",", true);

	FJsonArray InvalidTokens;
	for (int32 TokIdx = 0; TokIdx < Tokens.Num(); ++TokIdx)
	{
		FString CleanToken = Tokens[TokIdx].TrimStartAndEnd();
		CleanToken = CleanToken.Replace("(", "").Replace(")", "").Replace("\"", "");
		if (!CleanToken.IsEmpty() && !ApprovedBundles.Contains(CleanToken))
		{
			InvalidTokens.AddString(CleanToken);
		}
	}

	if (InvalidTokens.Num() > 0)
	{
		FJsonObject Violation;
		Violation.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Violation.SetStringField("rawBundlesTag", BundlesRaw);
		Violation.SetArrayField("unknownBundles", InvalidTokens);
		UnknownBundleEntries.AddObject(Violation);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", Assets.Num());
Report.SetNumberField("taggedAssets", TaggedAssets);
Report.SetNumberField("violationCount", UnknownBundleEntries.Num());
Report.SetArrayField("violations", UnknownBundleEntries);

if (UnknownBundleEntries.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AssetBundle vocabulary audit found {} assets using unapproved bundle names.", UnknownBundleEntries.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} bundled assets conform to the approved AssetBundle vocabulary.", TaggedAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
