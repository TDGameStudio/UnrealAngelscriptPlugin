/**
 * @version v1
 * @summary Verify that every /Game package dependency referenced by level assets still resolves to a valid package in AssetRegistry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-missing-external-referencer-packages
 */
/**
 * @begin check-missing-external-referencer-packages
 * @summary Traverse dependencies of /Game/Maps assets and report any /Game dependency package that returns no AssetData.
 * @topic CodeMode
 */
TArray<FAssetData> LevelAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Maps"), LevelAssets, true, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

FJsonArray BrokenLinks;
TSet<FName> CheckedDeps;
TSet<FName> MissingDeps;

for (int32 Index = 0; Index < LevelAssets.Num(); ++Index)
{
	FAssetData LevelAsset = LevelAssets[Index];
	TArray<FName> Dependencies;
	IAssetRegistry::GetDependencies(LevelAsset.PackageName, DepOptions, Dependencies);

	for (int32 DepIdx = 0; DepIdx < Dependencies.Num(); ++DepIdx)
	{
		FName DepPkg = Dependencies[DepIdx];
		FString DepStr = FString::Format("{}", DepPkg);
		if (!DepStr.StartsWith("/Game/"))
		{
			continue;
		}

		if (!CheckedDeps.Contains(DepPkg))
		{
			CheckedDeps.Add(DepPkg);
			TArray<FAssetData> Resolved;
			IAssetRegistry::GetAssetsByPackageName(DepPkg, Resolved, false);
			if (Resolved.Num() == 0)
			{
				MissingDeps.Add(DepPkg);
			}
		}

		if (MissingDeps.Contains(DepPkg))
		{
			FJsonObject Entry;
			Entry.SetStringField("sourcePackage", FString::Format("{}", LevelAsset.PackageName));
			Entry.SetStringField("missingDependency", DepStr);
			BrokenLinks.AddObject(Entry);
			UE_LOGFMT(LogAngelscript, Warning, "Missing dependency {} referenced by {}.", DepStr, LevelAsset.PackageName);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedLevelAssets", LevelAssets.Num());
Report.SetNumberField("uniqueDependenciesChecked", CheckedDeps.Num());
Report.SetNumberField("brokenLinkCount", BrokenLinks.Num());
Report.SetArrayField("brokenLinks", BrokenLinks);

UE_LOGFMT(LogAngelscript, Log, "Checked {} unique dependencies across {} map assets; found {} broken links.", CheckedDeps.Num(), LevelAssets.Num(), BrokenLinks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
