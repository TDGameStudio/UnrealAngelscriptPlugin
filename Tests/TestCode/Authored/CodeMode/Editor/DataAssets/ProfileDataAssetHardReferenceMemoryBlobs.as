/**
 * @version v1
 * @summary Audits UDataAsset hard package dependencies via IAssetRegistry::GetDependencies to catch unintended hard references to heavy art assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetManagerInspect
 *
 * profile-data-asset-hard-reference-memory-blobs
 */
/**
 * @begin profile-data-asset-hard-reference-memory-blobs
 * @summary Queries hard package dependencies on /Game/Data UDataAsset packages and flags references into Art, Meshes, or Audio directories.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Data"), Assets, true);

FAssetRegistryDependencyOptions HardOnlyOptions;
HardOnlyOptions.bIncludeHardPackageReferences = true;
HardOnlyOptions.bIncludeSoftPackageReferences = false;
HardOnlyOptions.bIncludeSearchableNames = false;
HardOnlyOptions.bIncludeHardManagementReferences = false;
HardOnlyOptions.bIncludeSoftManagementReferences = false;

FJsonArray Violations;
int32 ScannedDataAssets = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UDataAsset DataAsset = Cast<UDataAsset>(Assets[Index].GetAsset());
	if (DataAsset == nullptr)
	{
		continue;
	}

	ScannedDataAssets += 1;
	TArray<FName> HardDeps;
	IAssetRegistry::GetDependencies(Assets[Index].PackageName, HardOnlyOptions, HardDeps);

	FJsonArray HeavyDeps;
	for (int32 DIdx = 0; DIdx < HardDeps.Num(); ++DIdx)
	{
		FString DepPath = HardDeps[DIdx].ToString();
		if (DepPath.Contains("/Art/") || DepPath.Contains("/Meshes/") || DepPath.Contains("/Audio/") || DepPath.Contains("/VFX/"))
		{
			HeavyDeps.AddString(DepPath);
		}
	}

	if (HeavyDeps.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("dataAssetPath", DataAsset.GetPathName());
		Entry.SetNumberField("heavyHardDependencyCount", HeavyDeps.Num());
		Entry.SetArrayField("heavyHardDependencies", HeavyDeps);
		Violations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedDataAssets", ScannedDataAssets);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UDataAsset packages with hard references to heavy Art/Audio/VFX assets.", Violations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UDataAsset packages keep heavy content behind soft references.", ScannedDataAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
