/**
 * @version v1
 * @summary Audits UAssetUserData instances against AssetRegistry tag exports to ensure studio metadata attached to assets is searchable without loading packages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetUserData
 *
 * validate-asset-user-data-ser-tag-consistency
 */
/**
 * @begin validate-asset-user-data-ser-tag-consistency
 * @summary Cross-checks attached UAssetUserData classes on /Game/Characters assets against AssetRegistry tag values to catch missing GetAssetRegistryTags overrides.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

FJsonArray MissingRegistryTags;
int32 AssetsWithUserData = 0;
int32 ConsistentCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData AssetData = Assets[Index];
	UObject Obj = AssetData.GetAsset();
	if (Obj == nullptr)
	{
		continue;
	}

	TArray<UAssetUserData> UserDataList;
	if (!AssetUserDataAudit::GetAssetUserDataArray(Obj, UserDataList) || UserDataList.Num() == 0)
	{
		continue;
	}
	AssetsWithUserData += 1;

	FString TagValue;
	bool bHasUserDataTag = IAssetRegistry::GetAssetTagValue(AssetData, FName("AssetUserDataClasses"), TagValue) && !TagValue.IsEmpty();

	FJsonArray AttachedClassNames;
	for (int32 u = 0; u < UserDataList.Num(); ++u)
	{
		if (UserDataList[u] != nullptr)
		{
			AttachedClassNames.AddString(UserDataList[u].GetClass().GetName());
		}
	}

	if (!bHasUserDataTag)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", FString::Format("{}", AssetData.PackageName));
		Item.SetNumberField("attachedCount", UserDataList.Num());
		Item.SetArrayField("attachedClasses", AttachedClassNames);
		MissingRegistryTags.AddObject(Item);
	}
	else
	{
		ConsistentCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", Assets.Num());
Report.SetNumberField("assetsWithUserData", AssetsWithUserData);
Report.SetNumberField("consistentTagCount", ConsistentCount);
Report.SetNumberField("missingTagCount", MissingRegistryTags.Num());
Report.SetArrayField("missingRegistryTags", MissingRegistryTags);

if (MissingRegistryTags.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AssetUserData tag parity audit found {} assets with attached user data missing from AssetRegistry tags.", MissingRegistryTags.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} character assets with AssetUserData properly export AssetRegistry searchable tags.", ConsistentCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
