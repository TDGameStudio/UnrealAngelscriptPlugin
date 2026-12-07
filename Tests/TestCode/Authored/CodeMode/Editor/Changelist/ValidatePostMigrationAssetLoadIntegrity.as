/**
 * @version v1
 * @summary Validates post-migration integrity inside a receiving project by checking asset loadability and unresolved package dependencies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * validate-post-migration-asset-load-integrity
 */
/**
 * @begin validate-post-migration-asset-load-integrity
 * @summary Scans a freshly migrated destination folder, verifies every hard dependency exists in the receiving AssetRegistry, and test-loads migrated assets.
 * @topic CodeMode
 */
FName MigratedFolder = n"/Game/Weapons/ModularPistol";
TArray<FAssetData> MigratedAssets;
IAssetRegistry::GetAssetsByPath(MigratedFolder, MigratedAssets, true);

FAssetRegistryDependencyOptions HardOpts;
HardOpts.bIncludeHardPackageReferences = true;
HardOpts.bIncludeSoftPackageReferences = false;
HardOpts.bIncludeSearchableNames = false;
HardOpts.bIncludeSoftManagementReferences = false;
HardOpts.bIncludeHardManagementReferences = false;

int32 LoadedOkCount = 0;
FJsonArray LoadFailures;
FJsonArray MissingDeps;

for (int32 Idx = 0; Idx < MigratedAssets.Num(); ++Idx)
{
	FAssetData Asset = MigratedAssets[Idx];
	FName PkgName = Asset.PackageName;

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(PkgName, HardOpts, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = f"{Deps[DepIdx]}";
		if (DepStr.StartsWith("/Script/") || DepStr.StartsWith("/Engine/"))
		{
			continue;
		}

		TArray<FAssetData> TargetAssets;
		IAssetRegistry::GetAssetsByPackageName(Deps[DepIdx], TargetAssets);
		if (TargetAssets.Num() == 0)
		{
			FJsonObject Miss;
			Miss.SetStringField("migratedPackage", f"{PkgName}");
			Miss.SetStringField("missingDependency", DepStr);
			MissingDeps.AddObject(Miss);
		}
	}

	UObject LoadedObj = Asset.GetAsset();
	if (LoadedObj == nullptr)
	{
		FJsonObject Fail;
		Fail.SetStringField("packageName", f"{PkgName}");
		Fail.SetStringField("assetClass", Asset.AssetClassPath.ToString());
		Fail.SetStringField("reason", "GetAssetReturnedNull");
		LoadFailures.AddObject(Fail);
	}
	else
	{
		LoadedOkCount += 1;
	}
}

bool bIntegrityPassed = LoadFailures.Num() == 0 && MissingDeps.Num() == 0;
FJsonObject Report;
Report.SetStringField("migratedFolder", f"{MigratedFolder}");
Report.SetBoolField("integrityPassed", bIntegrityPassed);
Report.SetNumberField("totalMigratedAssets", MigratedAssets.Num());
Report.SetNumberField("loadedOkCount", LoadedOkCount);
Report.SetNumberField("loadFailureCount", LoadFailures.Num());
Report.SetNumberField("missingDependencyCount", MissingDeps.Num());
Report.SetArrayField("loadFailures", LoadFailures);
Report.SetArrayField("missingDependencies", MissingDeps);

if (!bIntegrityPassed)
{
	Warning(f"Post-migration integrity failed: {LoadFailures.Num()} load failures and {MissingDeps.Num()} missing dependencies.");
}
else
{
	Log(f"Post-migration integrity passed: all {LoadedOkCount} assets in {MigratedFolder} loaded cleanly.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
