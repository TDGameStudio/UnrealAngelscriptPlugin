/**
 * @version v1
 * @summary Audits gameplay packages under /Game/Gameplay/ for references pointing into /Game/Deprecated/ or to assets prefixed with DEPRECATED_.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-soft-references-to-deprecated-assets
 */
/**
 * @begin check-soft-references-to-deprecated-assets
 * @summary Walks direct dependencies of /Game/Gameplay/ packages and flags any reference whose path enters /Game/Deprecated/ or starts with DEPRECATED_.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> GameplayAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), GameplayAssets, true);

TSet<FName> CheckedPackages;
FJsonArray DeprecatedUsages;

for (int32 Index = 0; Index < GameplayAssets.Num(); ++Index)
{
	FName SourcePkg = GameplayAssets[Index].PackageName;
	if (CheckedPackages.Contains(SourcePkg))
	{
		continue;
	}
	CheckedPackages.Add(SourcePkg);

	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(SourcePkg, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", DirectDeps[DepIdx]);
		int32 LastSlash = -1;
		DepStr.FindLastChar('/', LastSlash);
		FString ShortName = LastSlash >= 0 ? DepStr.RightChop(LastSlash + 1) : DepStr;

		bool bInDeprecatedFolder = DepStr.StartsWith("/Game/Deprecated/") || DepStr.Contains("/Deprecated/");
		bool bDeprecatedPrefix = ShortName.StartsWith("DEPRECATED_") || ShortName.StartsWith("OLD_");
		if (bInDeprecatedFolder || bDeprecatedPrefix)
		{
			FJsonObject Usage;
			Usage.SetStringField("gameplayPackage", FString::Format("{}", SourcePkg));
			Usage.SetStringField("deprecatedTarget", DepStr);
			Usage.SetStringField("reason", bInDeprecatedFolder ? "DeprecatedDirectoryTarget" : "DeprecatedAssetPrefix");
			DeprecatedUsages.AddObject(Usage);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("gameplayPackagesChecked", CheckedPackages.Num());
Report.SetNumberField("deprecatedUsageCount", DeprecatedUsages.Num());
Report.SetArrayField("deprecatedUsages", DeprecatedUsages);

if (DeprecatedUsages.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Deprecation audit found {} gameplay references to deprecated assets.", DeprecatedUsages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} gameplay packages are free of deprecated asset references.", CheckedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
