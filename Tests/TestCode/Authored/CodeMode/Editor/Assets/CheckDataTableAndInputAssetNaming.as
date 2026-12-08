/**
 * @version v1
 * @summary Enforce DT_, DA_, IA_, and IMC_ naming prefixes on DataTable, DataAsset, Enhanced InputAction, and InputMappingContext assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-data-table-and-input-asset-naming
 */
/**
 * @begin check-data-table-and-input-asset-naming
 * @summary Filter DataTable, DataAsset, InputAction, and InputMappingContext assets under /Game and check required design prefixes.
 * @topic CodeMode
 */
FTopLevelAssetPath DataTablePath("/Script/Engine.DataTable");
FTopLevelAssetPath InputActionPath("/Script/EnhancedInput.InputAction");
FTopLevelAssetPath InputMappingPath("/Script/EnhancedInput.InputMappingContext");
FTopLevelAssetPath DataAssetPath("/Script/Engine.DataAsset");

FARFilter Filter;
Filter.bRecursivePaths = true;
Filter.bRecursiveClasses = true;
Filter.PackagePaths.Add(FName("/Game"));
Filter.ClassPaths.Add(DataTablePath);
Filter.ClassPaths.Add(InputActionPath);
Filter.ClassPaths.Add(InputMappingPath);
Filter.ClassPaths.Add(DataAssetPath);

TArray<FAssetData> Assets;
IAssetRegistry::GetAssets(Filter, Assets, true);

FJsonArray Violations;
int32 PassedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	FString Name = FString::Format("{}", Asset.AssetName);
	FString ExpectedPrefix = "DA_";

	if (Asset.AssetClassPath == DataTablePath)
	{
		ExpectedPrefix = "DT_";
	}
	else if (Asset.AssetClassPath == InputActionPath)
	{
		ExpectedPrefix = "IA_";
	}
	else if (Asset.AssetClassPath == InputMappingPath)
	{
		ExpectedPrefix = "IMC_";
	}

	if (Name.StartsWith(ExpectedPrefix))
	{
		PassedCount += 1;
	}
	else
	{
		FJsonObject Item;
		Item.SetStringField("path", Asset.GetObjectPathString());
		Item.SetStringField("expectedPrefix", ExpectedPrefix);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedDesignAssets", Assets.Num());
Report.SetNumberField("passedCount", PassedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Data/Input assets missing DT_/DA_/IA_/IMC_ prefixes.", Violations.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Data and Enhanced Input naming check scanned {} assets.", Assets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
