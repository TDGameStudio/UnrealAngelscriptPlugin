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
FName MigratedFolder = FName("/Game/Weapons/ModularPistol");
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
		FString DepStr = FString::Format("{}", Deps[DepIdx]);
		if (DepStr.StartsWith("/Script/") || DepStr.StartsWith("/Engine/"))
		{
			continue;
		}

		TArray<FAssetData> TargetAssets;
		IAssetRegistry::GetAssetsByPackageName(Deps[DepIdx], TargetAssets);
		if (TargetAssets.Num() == 0)
		{
			FJsonObject Miss;
			Miss.SetStringField("migratedPackage", FString::Format("{}", PkgName));
			Miss.SetStringField("missingDependency", DepStr);
			MissingDeps.AddObject(Miss);
		}
	}

	UObject LoadedObj = Asset.GetAsset();
	if (LoadedObj == nullptr)
	{
		FJsonObject Fail;
		Fail.SetStringField("packageName", FString::Format("{}", PkgName));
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
Report.SetStringField("migratedFolder", FString::Format("{}", MigratedFolder));
Report.SetBoolField("integrityPassed", bIntegrityPassed);
Report.SetNumberField("totalMigratedAssets", MigratedAssets.Num());
Report.SetNumberField("loadedOkCount", LoadedOkCount);
Report.SetNumberField("loadFailureCount", LoadFailures.Num());
Report.SetNumberField("missingDependencyCount", MissingDeps.Num());
Report.SetArrayField("loadFailures", LoadFailures);
Report.SetArrayField("missingDependencies", MissingDeps);

if (!bIntegrityPassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Post-migration integrity failed: {} load failures and {} missing dependencies.", LoadFailures.Num(), MissingDeps.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Post-migration integrity passed: all {} assets in {} loaded cleanly.", LoadedOkCount, MigratedFolder);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
