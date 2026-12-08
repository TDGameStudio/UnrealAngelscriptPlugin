/**
 * @version v1
 * @summary Detects stale APackedLevelActor blueprints whose stored packed hash no longer matches their source WorldAsset level contents.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * detect-stale-packed-level-actors-out-of-sync-with-source
 */
/**
 * @begin detect-stale-packed-level-actors-out-of-sync-with-source
 * @summary Inspects APackedLevelActor actors and 3-arg IAssetRegistry::GetDependencies against source level hashes to flag assemblies needing repack.
 * @topic CodeMode
 */
TArray<APackedLevelActor> PackedActors;
GetAllActorsOfClass(PackedActors);

FAssetRegistryDependencyOptions HardOptions;
HardOptions.bIncludeHardPackageReferences = true;
HardOptions.bIncludeSoftPackageReferences = false;
HardOptions.bIncludeSearchableNames = false;
HardOptions.bIncludeHardManagementReferences = false;
HardOptions.bIncludeSoftManagementReferences = false;

TMap<FString, bool> CheckedBlueprints;
int32 UniquePackBlueprints = 0;
int32 StaleBlueprintCount = 0;
FJsonArray StalePacks;

for (int32 Index = 0; Index < PackedActors.Num(); ++Index)
{
	APackedLevelActor Pack = PackedActors[Index];
	if (Pack == nullptr)
	{
		continue;
	}

	FString ClassPath = Pack.GetClass().GetPathName();
	bool bAlreadyChecked = false;
	if (CheckedBlueprints.Find(ClassPath, bAlreadyChecked))
	{
		continue;
	}
	CheckedBlueprints.Add(ClassPath, true);
	UniquePackBlueprints += 1;

	bool bIsOutOfDate = FPackedLevelActorUtils::IsPackedLevelActorOutOfDate(Pack);
	FName BlueprintPkg = FName(Pack.GetClass().GetOutermost().GetName());

	TArray<FName> HardDeps;
	IAssetRegistry::GetDependencies(BlueprintPkg, HardOptions, HardDeps);

	if (bIsOutOfDate)
	{
		StaleBlueprintCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "PackedLevelActor blueprint {} is out of sync with its source level asset.", ClassPath);

		FJsonObject Entry;
		Entry.SetStringField("actor", Pack.GetActorNameOrLabel());
		Entry.SetStringField("blueprintClassPath", ClassPath);
		Entry.SetNumberField("hardDependencyCount", HardDeps.Num());
		Entry.SetBoolField("needsRepack", true);
		StalePacks.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("placedPackedActorCount", PackedActors.Num());
Report.SetNumberField("uniquePackBlueprints", UniquePackBlueprints);
Report.SetNumberField("staleBlueprintCount", StaleBlueprintCount);
Report.SetArrayField("stalePacks", StalePacks);

UE_LOGFMT(LogAngelscript, Log, "Checked {} unique PackedLevelActor blueprints; found {} stale packs needing rebuild.", UniquePackBlueprints, StaleBlueprintCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
