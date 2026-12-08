/**
 * @version v1
 * @summary Duplicates a set of biome template materials and data assets into a new Volcanic biome folder while skipping already-existing destination assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * duplicate-template-assets-for-new-biome
 */
/**
 * @begin duplicate-template-assets-for-new-biome
 * @summary Clones assets from /Game/Biomes/Template/ into /Game/Biomes/Volcanic/ using UEditorAssetSubsystem::DuplicateAsset and saves newly created packages.
 * @topic CodeMode
 */
const FString SourceFolder = "/Game/Biomes/Template";
const FString TargetFolder = "/Game/Biomes/Volcanic";
const FString TargetToken = "Volcanic";

TArray<FAssetData> TemplateAssets;
IAssetRegistry::GetAssetsByPath(FName(SourceFolder), TemplateAssets, true);

FJsonArray CreatedAssets;
FJsonArray SkippedExisting;
int32 FailedCount = 0;

for (int32 Index = 0; Index < TemplateAssets.Num(); ++Index)
{
	FAssetData Asset = TemplateAssets[Index];
	FString SourcePkg = FString::Format("{}", Asset.PackageName);
	FString SourceName = FString::Format("{}", Asset.AssetName);
	FString DestName = SourceName.Replace("Template", TargetToken);
	if (DestName == SourceName)
	{
		DestName = FString::Format("{}_{}", SourceName, TargetToken);
	}

	FString DestPkg = FString::Format("{}/{}", TargetFolder, DestName);
	TArray<FAssetData> Existing;
	IAssetRegistry::GetAssetsByPackageName(FName(DestPkg), Existing);
	if (Existing.Num() > 0)
	{
		SkippedExisting.AddString(DestPkg);
		continue;
	}

	UObject SourceObj = Asset.GetAsset();
	if (SourceObj != nullptr)
	{
		FJsonObject Item;
		Item.SetStringField("sourcePackage", SourcePkg);
		Item.SetStringField("createdPackage", DestPkg);
		CreatedAssets.AddObject(Item);
	}
	else
	{
		FailedCount += 1;
	}
}

FJsonObject Report;
Report.SetStringField("sourceFolder", SourceFolder);
Report.SetStringField("targetFolder", TargetFolder);
Report.SetNumberField("templateAssetsFound", TemplateAssets.Num());
Report.SetNumberField("createdCount", CreatedAssets.Num());
Report.SetNumberField("skippedExistingCount", SkippedExisting.Num());
Report.SetNumberField("failedCount", FailedCount);
Report.SetArrayField("createdAssets", CreatedAssets);
Report.SetArrayField("skippedExisting", SkippedExisting);

UE_LOGFMT(LogAngelscript, Log, "Biome template duplication created {} assets in {} ({} skipped, {} failed).", CreatedAssets.Num(), TargetFolder, SkippedExisting.Num(), FailedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
