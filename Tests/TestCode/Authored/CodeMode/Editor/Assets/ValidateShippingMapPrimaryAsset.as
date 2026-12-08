/**
 * @version v1
 * @summary Validates that every shipping World map under /Game/Maps/Shipping/ carries a valid Map PrimaryAssetType registration in the AssetRegistry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * validate-shipping-map-primary-asset
 */
/**
 * @begin validate-shipping-map-primary-asset
 * @summary Filters World assets in /Game/Maps/Shipping/ and verifies PrimaryAssetType equals Map with a non-empty PrimaryAssetName tag.
 * @topic CodeMode
 */
TArray<FAssetData> MapAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Maps/Shipping"), MapAssets, true);

int32 WorldsAudited = 0;
int32 RegisteredWorlds = 0;
FJsonArray UnregisteredMaps;

for (int32 Index = 0; Index < MapAssets.Num(); ++Index)
{
	FAssetData Asset = MapAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("World"))
	{
		continue;
	}

	WorldsAudited += 1;
	FString PrimaryType;
	FString PrimaryName;
	bool bHasType = IAssetRegistry::GetAssetTagValue(Asset, FName("PrimaryAssetType"), PrimaryType);
	bool bHasName = IAssetRegistry::GetAssetTagValue(Asset, FName("PrimaryAssetName"), PrimaryName);

	if (!bHasType || PrimaryType != "Map" || !bHasName || PrimaryName.IsEmpty())
	{
		FJsonObject Violation;
		Violation.SetStringField("mapPackage", FString::Format("{}", Asset.PackageName));
		Violation.SetStringField("primaryAssetType", PrimaryType);
		Violation.SetStringField("primaryAssetName", PrimaryName);
		Violation.SetStringField("reason", !bHasType ? "MissingPrimaryAssetType" : (PrimaryType != "Map" ? "UnexpectedPrimaryAssetType" : "EmptyPrimaryAssetName"));
		UnregisteredMaps.AddObject(Violation);
	}
	else
	{
		RegisteredWorlds += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("shippingWorldsAudited", WorldsAudited);
Report.SetNumberField("registeredWorlds", RegisteredWorlds);
Report.SetNumberField("unregisteredCount", UnregisteredMaps.Num());
Report.SetArrayField("unregisteredMaps", UnregisteredMaps);

if (UnregisteredMaps.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Shipping map audit found {} maps missing valid Map PrimaryAssetId registration.", UnregisteredMaps.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} shipping maps have valid Map PrimaryAssetId tags.", RegisteredWorlds);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
