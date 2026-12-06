/**
 * @version v1
 * @summary Duplicates a set of biome template materials and data assets into a new Volcanic biome folder while skipping already-existing destination assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * duplicate-template-assets-for-new-biome
 */
/**
 * @begin duplicate-template-assets-for-new-biome
 * @summary Clones assets from /Game/Biomes/Template/ into /Game/Biomes/Volcanic/ using UEditorAssetSubsystem::DuplicateAsset and saves newly created packages.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for biome template duplication.");
}

const FString SourceFolder = "/Game/Biomes/Template";
const FString TargetFolder = "/Game/Biomes/Volcanic";
const FString TargetToken = "Volcanic";

TArray<FAssetData> TemplateAssets;
AssetRegistry::GetAssetsByPath(FName(SourceFolder), TemplateAssets, true);

FJsonArray CreatedAssets;
FJsonArray SkippedExisting;
int32 FailedCount = 0;

for (int32 Index = 0; Index < TemplateAssets.Num(); ++Index)
{
	FAssetData Asset = TemplateAssets[Index];
	FString SourcePkg = f"{Asset.PackageName}";
	FString SourceName = f"{Asset.AssetName}";
	FString DestName = SourceName.Replace("Template", TargetToken);
	if (DestName == SourceName)
	{
		DestName = f"{SourceName}_{TargetToken}";
	}

	FString DestPkg = f"{TargetFolder}/{DestName}";
	if (AssetSubsys.DoesAssetExist(DestPkg))
	{
		SkippedExisting.AddString(DestPkg);
		continue;
	}

	UObject Duplicated = AssetSubsys.DuplicateAsset(SourcePkg, DestPkg);
	if (Duplicated != nullptr)
	{
		AssetSubsys.SaveAsset(DestPkg, true);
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

Log(f"Biome template duplication created {CreatedAssets.Num()} assets in {TargetFolder} ({SkippedExisting.Num()} skipped, {FailedCount} failed).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
