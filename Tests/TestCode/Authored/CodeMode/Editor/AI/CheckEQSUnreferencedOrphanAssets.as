/**
 * @version v1
 * @summary Identifies unreferenced orphan UEnvQuery assets under /Game using hard and soft AssetRegistry referencer lookups.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-eqs-unreferenced-orphan-assets
 */
/**
 * @begin check-eqs-unreferenced-orphan-assets
 * @summary Queries IAssetRegistry::GetAssetsByClass for UEnvQuery packages, separates hard vs soft external referencers and dev-only references, and reports orphan EQS queries along with their outbound dependency counts.
 * @topic CodeMode
 */
TArray<FAssetData> EnvQueries;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/AIModule"), FName("EnvQuery")), EnvQueries);

FAssetRegistryDependencyOptions HardRefOptions;
HardRefOptions.bIncludeHardPackageReferences = true;
HardRefOptions.bIncludeSoftPackageReferences = false;

FAssetRegistryDependencyOptions SoftRefOptions;
SoftRefOptions.bIncludeHardPackageReferences = false;
SoftRefOptions.bIncludeSoftPackageReferences = true;

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

FJsonArray ZeroRefQueries;
FJsonArray DevOnlyQueries;
int32 ScannedGameQueries = 0;
int32 ProductionReferencedCount = 0;

for (int32 QIdx = 0; QIdx < EnvQueries.Num(); ++QIdx)
{
	FString PackageStr = EnvQueries[QIdx].PackageName.ToString();
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	ScannedGameQueries += 1;
	FName PackageName = EnvQueries[QIdx].PackageName;

	TArray<FName> HardRefs;
	IAssetRegistry::GetReferencers(PackageName, HardRefOptions, HardRefs);
	TArray<FName> SoftRefs;
	IAssetRegistry::GetReferencers(PackageName, SoftRefOptions, SoftRefs);

	int32 ProdHardRefs = 0;
	int32 ProdSoftRefs = 0;
	int32 DevOnlyRefs = 0;

	for (int32 HIdx = 0; HIdx < HardRefs.Num(); ++HIdx)
	{
		if (HardRefs[HIdx] == PackageName)
		{
			continue;
		}
		FString RefPath = HardRefs[HIdx].ToString();
		if (RefPath.StartsWith("/Game/Developers/") || RefPath.StartsWith("/Game/Test/"))
		{
			DevOnlyRefs += 1;
		}
		else
		{
			ProdHardRefs += 1;
		}
	}

	for (int32 SIdx = 0; SIdx < SoftRefs.Num(); ++SIdx)
	{
		if (SoftRefs[SIdx] == PackageName)
		{
			continue;
		}
		FString RefPath = SoftRefs[SIdx].ToString();
		if (RefPath.StartsWith("/Game/Developers/") || RefPath.StartsWith("/Game/Test/"))
		{
			DevOnlyRefs += 1;
		}
		else
		{
			ProdSoftRefs += 1;
		}
	}

	int32 TotalProdRefs = ProdHardRefs + ProdSoftRefs;
	if (TotalProdRefs > 0)
	{
		ProductionReferencedCount += 1;
		continue;
	}

	TArray<FName> OutboundDeps;
	IAssetRegistry::GetDependencies(PackageName, DepOptions, OutboundDeps);

	FJsonObject Entry;
	Entry.SetStringField("packageName", PackageStr);
	Entry.SetStringField("assetName", EnvQueries[QIdx].AssetName.ToString());
	Entry.SetStringField("objectPath", EnvQueries[QIdx].GetObjectPathString());
	Entry.SetNumberField("devOnlyRefCount", DevOnlyRefs);
	Entry.SetNumberField("outboundDependencyCount", OutboundDeps.Num());

	if (DevOnlyRefs > 0)
	{
		DevOnlyQueries.AddObject(Entry);
	}
	else
	{
		ZeroRefQueries.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedGameEnvQueries", ScannedGameQueries);
Report.SetNumberField("productionReferencedCount", ProductionReferencedCount);
Report.SetNumberField("zeroRefOrphanCount", ZeroRefQueries.Num());
Report.SetNumberField("devOnlyReferencedCount", DevOnlyQueries.Num());
Report.SetArrayField("zeroRefOrphans", ZeroRefQueries);
Report.SetArrayField("devOnlyReferencedQueries", DevOnlyQueries);

if (ZeroRefQueries.Num() > 0 || DevOnlyQueries.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "EQS orphan audit: {} unreferenced and {} dev-only UEnvQuery assets out of {} scanned.", ZeroRefQueries.Num(), DevOnlyQueries.Num(), ScannedGameQueries);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UEnvQuery assets under /Game have active production referencers.", ScannedGameQueries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
