/**
 * @version v1
 * @summary Audits plugin content mounts to detect unauthorized cross-plugin dependency boundary violations outside an approved core plugin whitelist.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-cross-plugin-dependency-boundaries
 */
/**
 * @begin check-cross-plugin-dependency-boundaries
 * @summary Extracts mount roots for all non-/Game and non-/Engine packages and flags cross-plugin dependencies targeting non-whitelisted plugins.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> AllAssets;
IAssetRegistry::GetAllAssets(AllAssets);

TSet<FString> AllowedSharedMounts;
AllowedSharedMounts.Add("/Engine/");
AllowedSharedMounts.Add("/Script/");
AllowedSharedMounts.Add("/CommonUI/");
AllowedSharedMounts.Add("/CoreSharedAssets/");

TSet<FName> ScannedPluginPackages;
FJsonArray BoundaryViolations;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FName PkgName = AllAssets[Index].PackageName;
	if (ScannedPluginPackages.Contains(PkgName))
	{
		continue;
	}

	FString PkgPath = f"{PkgName}";
	if (PkgPath.StartsWith("/Game/") || PkgPath.StartsWith("/Engine/") || PkgPath.StartsWith("/Script/"))
	{
		continue;
	}

	int32 SecondSlash = PkgPath.Find("/", ESearchCase::IgnoreCase, ESearchDir::FromStart, 1);
	if (SecondSlash <= 1)
	{
		continue;
	}

	FString OwnerMount = PkgPath.Left(SecondSlash + 1);
	ScannedPluginPackages.Add(PkgName);

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(PkgName, DepOptions, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepPath = f"{Deps[DepIdx]}";
		if (DepPath.StartsWith(OwnerMount))
		{
			continue;
		}

		int32 DepSecondSlash = DepPath.Find("/", ESearchCase::IgnoreCase, ESearchDir::FromStart, 1);
		if (DepSecondSlash <= 1)
		{
			continue;
		}

		FString TargetMount = DepPath.Left(DepSecondSlash + 1);
		if (AllowedSharedMounts.Contains(TargetMount))
		{
			continue;
		}

		FJsonObject Violation;
		Violation.SetStringField("ownerPlugin", OwnerMount);
		Violation.SetStringField("sourcePackage", PkgPath);
		Violation.SetStringField("targetMount", TargetMount);
		Violation.SetStringField("targetPackage", DepPath);
		BoundaryViolations.AddObject(Violation);
	}
}

FJsonObject Report;
Report.SetNumberField("pluginPackagesScanned", ScannedPluginPackages.Num());
Report.SetNumberField("violationCount", BoundaryViolations.Num());
Report.SetArrayField("violations", BoundaryViolations);

if (BoundaryViolations.Num() > 0)
{
	Warning(f"Found {BoundaryViolations.Num()} cross-plugin dependency boundary violations.");
}
else
{
	Log(f"Verified {ScannedPluginPackages.Num()} plugin packages obey mount dependency boundaries.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
