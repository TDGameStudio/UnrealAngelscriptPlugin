/**
 * @version v1
 * @summary Detects mutual circular package dependencies between Blueprint assets under /Game.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * detect-bp-circular-package-dependencies
 */
/**
 * @begin detect-bp-circular-package-dependencies
 * @summary Scans Blueprint package dependency edges via IAssetRegistry::GetDependencies to find mutual two-package Blueprint cycles.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

TSet<FName> BlueprintPackageSet;
for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	if (BlueprintAssets[Index].AssetClassPath.ToString().EndsWith(".Blueprint"))
	{
		BlueprintPackageSet.Add(BlueprintAssets[Index].PackageName);
	}
}

FJsonArray MutualCycles;
TSet<FString> ReportedPairs;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (!Asset.AssetClassPath.ToString().EndsWith(".Blueprint"))
	{
		continue;
	}

	FName PkgA = Asset.PackageName;
	TArray<FName> DepsA;
	IAssetRegistry::GetDependencies(PkgA, DepOptions, DepsA);

	for (int32 DepIdx = 0; DepIdx < DepsA.Num(); ++DepIdx)
	{
		FName PkgB = DepsA[DepIdx];
		if (PkgB == PkgA || !BlueprintPackageSet.Contains(PkgB))
		{
			continue;
		}

		TArray<FName> DepsB;
		IAssetRegistry::GetDependencies(PkgB, DepOptions, DepsB);
		if (!DepsB.Contains(PkgA))
		{
			continue;
		}

		FString NameA = FString::Format("{}", PkgA);
		FString NameB = FString::Format("{}", PkgB);
		FString CanonicalKey = FString::Format("{}<->{}", NameB, NameA);
		if (NameA < NameB)
		{
			CanonicalKey = FString::Format("{}<->{}", NameA, NameB);
		}
		if (ReportedPairs.Contains(CanonicalKey))
		{
			continue;
		}

		ReportedPairs.Add(CanonicalKey);
		FJsonObject Cycle;
		Cycle.SetStringField("packageA", NameA);
		Cycle.SetStringField("packageB", NameB);
		MutualCycles.AddObject(Cycle);
		UE_LOGFMT(LogAngelscript, Warning, "Circular Blueprint package dependency detected: {} <-> {}.", NameA, NameB);
	}
}

FJsonObject Report;
Report.SetNumberField("blueprintPackageCount", BlueprintPackageSet.Num());
Report.SetNumberField("mutualCycleCount", MutualCycles.Num());
Report.SetArrayField("mutualCycles", MutualCycles);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} Blueprint packages and detected {} mutual circular dependencies.", BlueprintPackageSet.Num(), MutualCycles.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
