/**
 * @version v1
 * @summary Measures direct hard dependency fan-out per Blueprint and flags hub assets exceeding forty dependencies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * profile-blueprint-hard-dependency-fanout
 */
/**
 * @begin profile-blueprint-hard-dependency-fanout
 * @summary Queries IAssetRegistry::GetDependencies for Blueprint packages under /Game and reports high fan-out dependency hubs.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

const int32 FanoutLimit = 40;
FJsonArray HubBlueprints;
int32 AuditedBlueprints = 0;
int32 MaxFanout = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (!Asset.AssetClassPath.ToString().EndsWith(".Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	TArray<FName> Dependencies;
	IAssetRegistry::GetDependencies(Asset.PackageName, DepOptions, Dependencies);

	int32 GameDependencyCount = 0;
	for (int32 DepIdx = 0; DepIdx < Dependencies.Num(); ++DepIdx)
	{
		FString DepPath = FString::Format("{}", Dependencies[DepIdx]);
		if (DepPath.StartsWith("/Game/"))
		{
			GameDependencyCount += 1;
		}
	}

	if (GameDependencyCount > MaxFanout)
	{
		MaxFanout = GameDependencyCount;
	}

	if (GameDependencyCount > FanoutLimit)
	{
		FJsonObject Entry;
		Entry.SetStringField("package", FString::Format("{}", Asset.PackageName));
		Entry.SetNumberField("gameDependencyCount", GameDependencyCount);
		Entry.SetNumberField("totalDependencyCount", Dependencies.Num());
		HubBlueprints.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "High Blueprint dependency fan-out in {}: {} /Game/ dependencies.", Asset.PackageName, GameDependencyCount);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("fanoutLimit", FanoutLimit);
Report.SetNumberField("maxObservedFanout", MaxFanout);
Report.SetNumberField("hubBlueprintCount", HubBlueprints.Num());
Report.SetArrayField("hubBlueprints", HubBlueprints);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints: {} exceed {} /Game/ dependencies (max: {}).", AuditedBlueprints, HubBlueprints.Num(), FanoutLimit, MaxFanout);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
