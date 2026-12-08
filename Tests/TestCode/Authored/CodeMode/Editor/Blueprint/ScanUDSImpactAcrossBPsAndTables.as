/**
 * @version v1
 * @summary Scans all UserDefinedStruct assets to map their blast radius across referencing Blueprints, WidgetBlueprints, AnimBlueprints, and DataTables.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * scan-uds-impact-across-b-ps-and-tables
 */
/**
 * @begin scan-uds-impact-across-b-ps-and-tables
 * @summary Resolves AssetRegistry referencers for every UserDefinedStruct under /Game and categorizes consumers into Blueprints, Widgets, and DataTables.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true);

TMap<FName, FName> PackageToClassMap;
for (int32 Idx = 0; Idx < AllAssets.Num(); ++Idx)
{
	PackageToClassMap.Add(AllAssets[Idx].PackageName, FName(AllAssets[Idx].AssetClassPath.ToString()));
}

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

int32 StructCount = 0;
int32 HighRiskStructCount = 0;
FJsonArray StructImpacts;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	if (!Asset.AssetClassPath.ToString().EndsWith(".UserDefinedStruct"))
	{
		continue;
	}

	StructCount += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);

	int32 BPRefs = 0;
	int32 WidgetRefs = 0;
	int32 DataTableRefs = 0;
	int32 OtherRefs = 0;

	for (int32 RIdx = 0; RIdx < Referencers.Num(); ++RIdx)
	{
		FName RefClass;
		if (!PackageToClassMap.Find(Referencers[RIdx], RefClass))
		{
			OtherRefs += 1;
			continue;
		}

		if (RefClass == FName("Blueprint") || RefClass == FName("AnimBlueprint"))
		{
			BPRefs += 1;
		}
		else if (RefClass == FName("WidgetBlueprint"))
		{
			WidgetRefs += 1;
		}
		else if (RefClass == FName("DataTable"))
		{
			DataTableRefs += 1;
		}
		else
		{
			OtherRefs += 1;
		}
	}

	bool bHighRisk = Referencers.Num() >= 15 || DataTableRefs >= 2;
	if (bHighRisk)
	{
		HighRiskStructCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("structPackage", Asset.PackageName.ToString());
	Entry.SetNumberField("totalReferencers", Referencers.Num());
	Entry.SetNumberField("blueprintRefs", BPRefs);
	Entry.SetNumberField("widgetBlueprintRefs", WidgetRefs);
	Entry.SetNumberField("dataTableRefs", DataTableRefs);
	Entry.SetNumberField("otherRefs", OtherRefs);
	Entry.SetBoolField("highBlastRadius", bHighRisk);
	StructImpacts.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("userDefinedStructCount", StructCount);
Report.SetNumberField("highRiskStructCount", HighRiskStructCount);
Report.SetArrayField("structImpacts", StructImpacts);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} UserDefinedStructs across /Game; {} have high schema-change blast radius across BPs and DataTables.", StructCount, HighRiskStructCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
