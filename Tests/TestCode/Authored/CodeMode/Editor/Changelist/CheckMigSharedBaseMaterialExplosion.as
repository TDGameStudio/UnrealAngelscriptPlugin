/**
 * @version v1
 * @summary Detects shared master material, material parameter collection, or mega-atlas dependency fan-out explosions during asset migration.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-mig-shared-base-material-explosion
 */
/**
 * @begin check-mig-shared-base-material-explosion
 * @summary Measures how many external packages outside the migration root folder are pulled in through shared materials and flags high-fanout bridge nodes.
 * @topic CodeMode
 */
FString MigrationPrefix = "/Game/Props/HeroProps";
int32 HighFanoutThreshold = 15;

TArray<FAssetData> RootAssets;
IAssetRegistry::GetAssetsByPath(FName(MigrationPrefix), RootAssets, true);

FAssetRegistryDependencyOptions HardOpts;
HardOpts.bIncludeHardPackageReferences = true;
HardOpts.bIncludeSoftPackageReferences = false;
HardOpts.bIncludeSearchableNames = false;
HardOpts.bIncludeSoftManagementReferences = false;
HardOpts.bIncludeHardManagementReferences = false;

TSet<FName> InternalSet;
TArray<FName> Frontier;
for (int32 Idx = 0; Idx < RootAssets.Num(); ++Idx)
{
	InternalSet.Add(RootAssets[Idx].PackageName);
	Frontier.Add(RootAssets[Idx].PackageName);
}

TSet<FName> Visited;
for (int32 Idx = 0; Idx < Frontier.Num(); ++Idx)
{
	Visited.Add(Frontier[Idx]);
}

TMap<FString, int32> ExternalSubtreeFanout;
int32 ExternalPackagesPulled = 0;
int32 Cursor = 0;

while (Cursor < Frontier.Num())
{
	FName Current = Frontier[Cursor];
	Cursor += 1;

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Current, HardOpts, Deps);
	int32 ExternalDirectDeps = 0;

	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", Deps[DepIdx]);
		if (!DepStr.StartsWith("/Game/"))
		{
			continue;
		}
		if (!DepStr.StartsWith(MigrationPrefix))
		{
			ExternalDirectDeps += 1;
		}
		if (!Visited.Contains(Deps[DepIdx]))
		{
			Visited.Add(Deps[DepIdx]);
			Frontier.Add(Deps[DepIdx]);
			if (!DepStr.StartsWith(MigrationPrefix))
			{
				ExternalPackagesPulled += 1;
			}
		}
	}

	FString CurStr = FString::Format("{}", Current);
	if (!CurStr.StartsWith(MigrationPrefix) && ExternalDirectDeps >= HighFanoutThreshold)
	{
		ExternalSubtreeFanout.Add(CurStr, ExternalDirectDeps);
	}
}

FJsonArray ExplosionBridges;
TArray<FString> BridgeKeys;
ExternalSubtreeFanout.GetKeys(BridgeKeys);
for (int32 KIdx = 0; KIdx < BridgeKeys.Num(); ++KIdx)
{
	FString BridgePkg = BridgeKeys[KIdx];
	int32 OutDegree = 0;
	ExternalSubtreeFanout.Find(BridgePkg, OutDegree);
	FJsonObject Bridge;
	Bridge.SetStringField("bridgePackage", BridgePkg);
	Bridge.SetNumberField("directExternalDependencies", OutDegree);
	ExplosionBridges.AddObject(Bridge);
}

float ExpansionRatio = RootAssets.Num() > 0 ? float(ExternalPackagesPulled) / float(RootAssets.Num()) : 0.0f;
FJsonObject Report;
Report.SetStringField("migrationPrefix", MigrationPrefix);
Report.SetNumberField("rootPackageCount", InternalSet.Num());
Report.SetNumberField("externalPackagesPulled", ExternalPackagesPulled);
Report.SetNumberField("expansionRatio", ExpansionRatio);
Report.SetNumberField("highFanoutBridgeCount", ExplosionBridges.Num());
Report.SetArrayField("highFanoutBridges", ExplosionBridges);

if (ExplosionBridges.Num() > 0 || ExpansionRatio > 5.0f)
{
	UE_LOGFMT(LogAngelscript, Warning, "Migration fan-out alert: {} root packages pull {} external packages (ratio {}).", InternalSet.Num(), ExternalPackagesPulled, ExpansionRatio);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Migration fan-out within bounds: {} external dependencies (ratio {}).", ExternalPackagesPulled, ExpansionRatio);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
