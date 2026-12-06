/**
 * @version v1
 * @summary Detects mutual circular package dependencies between Blueprint assets under /Game.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * detect-blueprint-circular-package-dependencies
 */
/**
 * @begin detect-blueprint-circular-package-dependencies
 * @summary Scans Blueprint package dependency edges via AssetRegistry::GetDependencies to find mutual two-package Blueprint cycles.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> BlueprintAssets;
AssetRegistry::GetAssetsByPath(n"/Game", BlueprintAssets, true);

TSet<FName> BlueprintPackageSet;
for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	if (BlueprintAssets[Index].AssetClassPath.AssetName == n"Blueprint")
	{
		BlueprintPackageSet.Add(BlueprintAssets[Index].PackageName);
	}
}

FJsonArray MutualCycles;
TSet<FString> ReportedPairs;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != n"Blueprint")
	{
		continue;
	}

	FName PkgA = Asset.PackageName;
	TArray<FName> DepsA;
	AssetRegistry::GetDependencies(PkgA, DepOptions, DepsA);

	for (int32 DepIdx = 0; DepIdx < DepsA.Num(); ++DepIdx)
	{
		FName PkgB = DepsA[DepIdx];
		if (PkgB == PkgA || !BlueprintPackageSet.Contains(PkgB))
		{
			continue;
		}

		TArray<FName> DepsB;
		AssetRegistry::GetDependencies(PkgB, DepOptions, DepsB);
		if (!DepsB.Contains(PkgA))
		{
			continue;
		}

		FString NameA = f"{PkgA}";
		FString NameB = f"{PkgB}";
		FString CanonicalKey = NameA < NameB ? f"{NameA}<->{NameB}" : f"{NameB}<->{NameA}";
		if (ReportedPairs.Contains(CanonicalKey))
		{
			continue;
		}

		ReportedPairs.Add(CanonicalKey);
		FJsonObject Cycle;
		Cycle.SetStringField("packageA", NameA);
		Cycle.SetStringField("packageB", NameB);
		MutualCycles.AddObject(Cycle);
		Warning(f"Circular Blueprint package dependency detected: {NameA} <-> {NameB}.");
	}
}

FJsonObject Report;
Report.SetNumberField("blueprintPackageCount", BlueprintPackageSet.Num());
Report.SetNumberField("mutualCycleCount", MutualCycles.Num());
Report.SetArrayField("mutualCycles", MutualCycles);

Log(f"Scanned {BlueprintPackageSet.Num()} Blueprint packages and detected {MutualCycles.Num()} mutual circular dependencies.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
