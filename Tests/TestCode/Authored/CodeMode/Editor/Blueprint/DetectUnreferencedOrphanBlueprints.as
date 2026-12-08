/**
 * @version v1
 * @summary Detects unreferenced orphan Blueprint assets under /Game/Blueprints that have zero incoming referencers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * detect-unreferenced-orphan-blueprints
 */
/**
 * @begin detect-unreferenced-orphan-blueprints
 * @summary Queries IAssetRegistry::GetReferencers for every Blueprint under /Game/Blueprints to identify unused orphan assets eligible for cleanup.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Blueprints"), BlueprintAssets, true);

FJsonArray OrphanBlueprints;
int32 AuditedBlueprints = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (!Asset.AssetClassPath.ToString().EndsWith(".Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, DepOptions, Referencers);

	int32 ExternalReferencers = 0;
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		if (Referencers[RefIdx] != Asset.PackageName)
		{
			ExternalReferencers += 1;
		}
	}

	if (ExternalReferencers == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("package", FString::Format("{}", Asset.PackageName));
		Entry.SetStringField("assetName", FString::Format("{}", Asset.AssetName));
		OrphanBlueprints.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("orphanBlueprintCount", OrphanBlueprints.Num());
Report.SetArrayField("orphanBlueprints", OrphanBlueprints);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints under /Game/Blueprints: found {} unreferenced orphan Blueprints.", AuditedBlueprints, OrphanBlueprints.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
