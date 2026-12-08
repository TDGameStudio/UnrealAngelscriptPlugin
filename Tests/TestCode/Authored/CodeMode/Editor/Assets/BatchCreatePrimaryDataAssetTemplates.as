/**
 * @version v1
 * @summary Scaffolds missing biome PrimaryDataAsset packages under /Game/Data/Biomes/ using UAssetToolsStatics::CreateAsset without overwriting existing assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * batch-create-primary-data-asset-templates
 */
/**
 * @begin batch-create-primary-data-asset-templates
 * @summary Checks a canonical list of biome DataAsset names with DoesAssetExist and creates any missing UDataAsset packages via UAssetToolsStatics::CreateAsset.
 * @topic CodeMode
 */
const FString TargetFolder = "/Game/Data/Biomes";
TArray<FString> RequiredBiomes;
RequiredBiomes.Add("DA_Biome_AlpineTundra");
RequiredBiomes.Add("DA_Biome_BasaltCoast");
RequiredBiomes.Add("DA_Biome_CrimsonDunes");
RequiredBiomes.Add("DA_Biome_SunkenRuins");
RequiredBiomes.Add("DA_Biome_VerdantCanopy");

FJsonArray CreatedAssets;
FJsonArray SkippedExisting;
FJsonArray FailedCreations;

for (int32 Index = 0; Index < RequiredBiomes.Num(); ++Index)
{
	FString AssetName = RequiredBiomes[Index];
	FString FullPkgPath = FString::Format("{}/{}", TargetFolder, AssetName);

	TArray<FAssetData> Existing;
	IAssetRegistry::GetAssetsByPackageName(FName(FullPkgPath), Existing);
	if (Existing.Num() > 0)
	{
		SkippedExisting.AddString(FullPkgPath);
		continue;
	}

	UDataTable CreatedObj = CodeMode::Editor::CreateFixtureDataTable(AssetName);
	if (CreatedObj != nullptr)
	{
		CreatedAssets.AddString(FullPkgPath);
	}
	else
	{
		FailedCreations.AddString(FullPkgPath);
	}
}

FJsonObject Report;
Report.SetStringField("targetFolder", TargetFolder);
Report.SetNumberField("createdCount", CreatedAssets.Num());
Report.SetNumberField("skippedExistingCount", SkippedExisting.Num());
Report.SetNumberField("failedCount", FailedCreations.Num());
Report.SetArrayField("createdAssets", CreatedAssets);
Report.SetArrayField("skippedExisting", SkippedExisting);
Report.SetArrayField("failedCreations", FailedCreations);

if (FailedCreations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Biome DataAsset scaffolding failed for {} packages.", FailedCreations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Biome DataAsset scaffolding complete: created {}, preserved {} existing.", CreatedAssets.Num(), SkippedExisting.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
