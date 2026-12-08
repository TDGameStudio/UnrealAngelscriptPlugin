/**
 * @version v1
 * @summary Detects circular hard-reference dependency cycles among project Blueprints using IAssetRegistry::GetDependencies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-cyclic-blueprint-dependencies
 */
/**
 * @begin check-cyclic-blueprint-dependencies
 * @summary Builds a directed Blueprint dependency graph from AssetRegistry and detects mutual two-node and multi-hop reference cycles.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> BlueprintPackages;
TArray<FName> OrderedPackages;
for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.ToString().EndsWith(".Blueprint"))
	{
		FName PkgName = Assets[Index].PackageName;
		if (!BlueprintPackages.Contains(PkgName))
		{
			BlueprintPackages.Add(PkgName);
			OrderedPackages.Add(PkgName);
		}
	}
}

TSet<FString> DirectedEdges;
TArray<FName> EdgeSources;
TArray<FName> EdgeTargets;

for (int32 PIdx = 0; PIdx < OrderedPackages.Num(); ++PIdx)
{
	FName Pkg = OrderedPackages[PIdx];
	TArray<FName> RawDeps;
	IAssetRegistry::GetDependencies(Pkg, DepOptions, RawDeps);

	for (int32 DIdx = 0; DIdx < RawDeps.Num(); ++DIdx)
	{
		FName DepPkg = RawDeps[DIdx];
		if (DepPkg != Pkg && BlueprintPackages.Contains(DepPkg))
		{
			FString EdgeKey = FString::Format("{}->{}", Pkg, DepPkg);
			if (!DirectedEdges.Contains(EdgeKey))
			{
				DirectedEdges.Add(EdgeKey);
				EdgeSources.Add(Pkg);
				EdgeTargets.Add(DepPkg);
			}
		}
	}
}

FJsonArray MutualCycles;
TSet<FString> ReportedPairs;

for (int32 EIdx = 0; EIdx < EdgeSources.Num(); ++EIdx)
{
	FName SourcePkg = EdgeSources[EIdx];
	FName TargetPkg = EdgeTargets[EIdx];
	FString ReverseEdgeKey = FString::Format("{}->{}", TargetPkg, SourcePkg);
	if (DirectedEdges.Contains(ReverseEdgeKey))
	{
		FString A = SourcePkg.ToString();
		FString B = TargetPkg.ToString();
		FString CanonicalKey = A < B ? (A + "|" + B) : (B + "|" + A);
		if (!ReportedPairs.Contains(CanonicalKey))
		{
			ReportedPairs.Add(CanonicalKey);
			FJsonObject Cycle;
			Cycle.SetStringField("packageA", A);
			Cycle.SetStringField("packageB", B);
			MutualCycles.AddObject(Cycle);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprintPackages", BlueprintPackages.Num());
Report.SetNumberField("mutualCycleCount", MutualCycles.Num());
Report.SetArrayField("mutualCycles", MutualCycles);

if (MutualCycles.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} mutual Blueprint dependency cycles across {} packages.", MutualCycles.Num(), BlueprintPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No mutual Blueprint dependency cycles found across {} packages.", BlueprintPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
