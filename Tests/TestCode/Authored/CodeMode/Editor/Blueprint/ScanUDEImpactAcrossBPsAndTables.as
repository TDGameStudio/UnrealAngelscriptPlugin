/**
 * @version v1
 * @summary Scans all UserDefinedEnum assets to quantify consumer fanout across Blueprints, DataTables, and DataAssets prior to C++ or AngelScript promotion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * scan-ude-impact-across-b-ps-and-tables
 */
/**
 * @begin scan-ude-impact-across-b-ps-and-tables
 * @summary Resolves AssetRegistry referencers for every UserDefinedEnum under /Game to identify high-fanout Blueprint enums for native UENUM promotion.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true);

TMap<FName, FName> PackageClassIndex;
for (int32 Idx = 0; Idx < AllAssets.Num(); ++Idx)
{
	PackageClassIndex.Add(AllAssets[Idx].PackageName, FName(AllAssets[Idx].AssetClassPath.ToString()));
}

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

int32 EnumCount = 0;
int32 PromotionCandidates = 0;
FJsonArray EnumImpactList;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	if (!Asset.AssetClassPath.ToString().EndsWith(".UserDefinedEnum"))
	{
		continue;
	}

	EnumCount += 1;
	TArray<FName> Refs;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Refs);

	int32 BlueprintConsumers = 0;
	int32 TableConsumers = 0;
	int32 DataAssetConsumers = 0;

	for (int32 RIdx = 0; RIdx < Refs.Num(); ++RIdx)
	{
		FName RefClass;
		if (!PackageClassIndex.Find(Refs[RIdx], RefClass))
		{
			continue;
		}
		if (RefClass == FName("Blueprint") || RefClass == FName("WidgetBlueprint") || RefClass == FName("AnimBlueprint"))
		{
			BlueprintConsumers += 1;
		}
		else if (RefClass == FName("DataTable"))
		{
			TableConsumers += 1;
		}
		else if (RefClass == FName("DataAsset") || RefClass == FName("PrimaryDataAsset"))
		{
			DataAssetConsumers += 1;
		}
	}

	bool bRecommendPromotion = Refs.Num() >= 8;
	if (bRecommendPromotion)
	{
		PromotionCandidates += 1;
	}

	FJsonObject Row;
	Row.SetStringField("enumPackage", Asset.PackageName.ToString());
	Row.SetNumberField("totalConsumers", Refs.Num());
	Row.SetNumberField("blueprintConsumers", BlueprintConsumers);
	Row.SetNumberField("dataTableConsumers", TableConsumers);
	Row.SetNumberField("dataAssetConsumers", DataAssetConsumers);
	Row.SetBoolField("recommendNativePromotion", bRecommendPromotion);
	EnumImpactList.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("userDefinedEnumCount", EnumCount);
Report.SetNumberField("promotionCandidates", PromotionCandidates);
Report.SetArrayField("enumImpacts", EnumImpactList);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} UserDefinedEnums; {} have 8+ consumers and are strong candidates for native AngelScript UENUM promotion.", EnumCount, PromotionCandidates);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
