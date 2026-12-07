/**
 * @version v1
 * @summary Executes AssetTools::MigratePackages on a pre-filtered clean package list and writes a structured migration manifest for post-import verification.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * execute-filtered-asset-tools-migrate-packages
 */
/**
 * @begin execute-filtered-asset-tools-migrate-packages
 * @summary Invokes IAssetTools::MigratePackages with explicit destination directory and non-interactive overwrite policy, then exports a manifest JSON.
 * @topic CodeMode
 */
FName SourceFolder = n"/Game/Weapons/ModularPistol";
FString DestinationContentDir = "D:/TargetProjects/CoopShooter/Content/";
bool bAllowOverwriteExisting = false;

TArray<FAssetData> CandidateAssets;
IAssetRegistry::GetAssetsByPath(SourceFolder, CandidateAssets, true);

TArray<FName> PackagesToMigrate;
TSet<FName> SeenPackages;
FJsonArray ExcludedLog;

for (int32 Idx = 0; Idx < CandidateAssets.Num(); ++Idx)
{
	FAssetData Item = CandidateAssets[Idx];
	FName PkgName = Item.PackageName;
	if (SeenPackages.Contains(PkgName))
	{
		continue;
	}
	SeenPackages.Add(PkgName);

	FString PkgStr = f"{PkgName}";
	if (Item.IsRedirector() || PkgStr.Contains("/Test_") || PkgStr.Contains("/WIP/"))
	{
		ExcludedLog.AddString(PkgStr);
		continue;
	}

	PackagesToMigrate.Add(PkgName);
}

FMigrationOptions MigrateOpts;
MigrateOpts.bPrompt = false;
MigrateOpts.bIgnoreDependencies = false;
MigrateOpts.AssetConflict = bAllowOverwriteExisting ? EAssetMigrationConflict::Overwrite : EAssetMigrationConflict::Skip;

bool bExecuted = false;
if (PackagesToMigrate.Num() > 0)
{
	bExecuted = AssetTools::MigratePackages(PackagesToMigrate, DestinationContentDir, MigrateOpts);
}

FJsonArray MigratedJsonList;
for (int32 Idx = 0; Idx < PackagesToMigrate.Num(); ++Idx)
{
	MigratedJsonList.AddString(f"{PackagesToMigrate[Idx]}");
}

FJsonObject Manifest;
Manifest.SetStringField("sourceFolder", f"{SourceFolder}");
Manifest.SetStringField("destinationContentDir", DestinationContentDir);
Manifest.SetBoolField("allowOverwrite", bAllowOverwriteExisting);
Manifest.SetBoolField("migrationSucceeded", bExecuted);
Manifest.SetNumberField("migratedRootCount", PackagesToMigrate.Num());
Manifest.SetNumberField("excludedCount", ExcludedLog.Num());
Manifest.SetArrayField("migratedRootPackages", MigratedJsonList);
Manifest.SetArrayField("excludedPackages", ExcludedLog);

FString ManifestPath = f"{FPaths::ProjectSavedDir()}Migration/LastMigrationManifest.json";
FFileHelper::SaveStringToFile(Manifest.SaveToString(true), ManifestPath);
Manifest.SetStringField("manifestSavedPath", ManifestPath);

if (!bExecuted)
{
	Warning(f"AssetTools::MigratePackages did not complete cleanly for {SourceFolder} ({PackagesToMigrate.Num()} roots).");
}
else
{
	Log(f"Migrated {PackagesToMigrate.Num()} root packages from {SourceFolder} to {DestinationContentDir}; manifest saved to {ManifestPath}.");
}

CodeMode::SetResultJson(Manifest.SaveToString(false));
/** @end */
