/**
 * @version v1
 * @summary Audits base /Game assets via IAssetRegistry::GetDependencies to enforce zero illegal references into /GameFeatures plugin content.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:GameFeaturesInspect
 *
 * check-game-feature-asset-deps-boundary
 */
/**
 * @begin check-game-feature-asset-deps-boundary
 * @summary Queries hard and soft package dependencies of /Game assets and flags any cross-boundary reference into a GameFeatures plugin mount.
 * @topic CodeMode
 */
TArray<FAssetData> BaseAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BaseAssets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;
DepOptions.bIncludeSearchableNames = false;

FJsonArray BoundaryViolations;
TSet<FName> CheckedPackages;

for (int32 Index = 0; Index < BaseAssets.Num(); ++Index)
{
	FName PackageName = BaseAssets[Index].PackageName;
	if (CheckedPackages.Contains(PackageName))
	{
		continue;
	}
	CheckedPackages.Add(PackageName);

	TArray<FName> Dependencies;
	IAssetRegistry::GetDependencies(PackageName, DepOptions, Dependencies);

	for (int32 DIdx = 0; DIdx < Dependencies.Num(); ++DIdx)
	{
		FString DepStr = Dependencies[DIdx].ToString();
		if (DepStr.StartsWith("/GameFeatures/") || DepStr.Contains("/GameFeatures/"))
		{
			FJsonObject Violation;
			Violation.SetStringField("basePackage", PackageName.ToString());
			Violation.SetStringField("illegalFeatureDependency", DepStr);
			BoundaryViolations.AddObject(Violation);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedBasePackages", CheckedPackages.Num());
Report.SetNumberField("boundaryViolationCount", BoundaryViolations.Num());
Report.SetArrayField("boundaryViolations", BoundaryViolations);

if (BoundaryViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} illegal base-game references into GameFeatures plugin packages.", BoundaryViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified modular isolation across {} base /Game packages with zero GameFeatures boundary leaks.", CheckedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
