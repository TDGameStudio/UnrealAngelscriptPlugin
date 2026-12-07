/**
 * @version v1
 * @summary Detect multi-hop redirector chains where one UObjectRedirector package depends on another UObjectRedirector package.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * detect-chained-redirector-targets
 */
/**
 * @begin detect-chained-redirector-targets
 * @summary Build a set of all redirector package names and check each redirector's hard dependencies for redirect-to-redirect chains.
 * @topic CodeMode
 */
TArray<FAssetData> Redirectors;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath("/Script/CoreUObject.ObjectRedirector"), Redirectors, false);

TSet<FName> RedirectorPackages;
for (int32 Index = 0; Index < Redirectors.Num(); ++Index)
{
	RedirectorPackages.Add(Redirectors[Index].PackageName);
}

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;

FJsonArray ChainedRedirectors;
for (int32 Index = 0; Index < Redirectors.Num(); ++Index)
{
	FAssetData Current = Redirectors[Index];
	TArray<FName> Dependencies;
	IAssetRegistry::GetDependencies(Current.PackageName, DepOptions, Dependencies);

	for (int32 DepIdx = 0; DepIdx < Dependencies.Num(); ++DepIdx)
	{
		FName TargetPkg = Dependencies[DepIdx];
		if (TargetPkg != Current.PackageName && RedirectorPackages.Contains(TargetPkg))
		{
			FJsonObject ChainEntry;
			ChainEntry.SetStringField("sourceRedirector", f"{Current.PackageName}");
			ChainEntry.SetStringField("chainedTargetRedirector", f"{TargetPkg}");
			ChainedRedirectors.AddObject(ChainEntry);
			Warning(f"Chained redirector detected: {Current.PackageName} -> {TargetPkg}");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalRedirectors", Redirectors.Num());
Report.SetNumberField("chainedCount", ChainedRedirectors.Num());
Report.SetArrayField("chains", ChainedRedirectors);

Log(f"Scanned {Redirectors.Num()} redirectors and found {ChainedRedirectors.Num()} redirect-to-redirect chains.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
