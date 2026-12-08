/**
 * @version v1
 * @summary Audits UOpenColorIOConfiguration assets via AssetRegistry to flag duplicate config assets and unreferenced orphans.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-ocio-config-asset-refs-and-duplicates
 */
/**
 * @begin check-ocio-config-asset-refs-and-duplicates
 * @summary Queries all project UOpenColorIOConfiguration assets and their AssetRegistry referencers to enforce a single canonical OCIO config policy.
 * @topic CodeMode
 */
TArray<FAssetData> OcioAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/OpenColorIO"), FName("OpenColorIOConfiguration")), OcioAssets);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray ConfigInventory;
int32 ProjectConfigCount = 0;
int32 UnreferencedConfigCount = 0;

for (int32 Index = 0; Index < OcioAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", OcioAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	ProjectConfigCount += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(OcioAssets[Index].PackageName, RefOptions, Referencers);
	if (Referencers.Num() == 0)
	{
		UnreferencedConfigCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("packageName", PackageStr);
	Entry.SetStringField("assetName", FString::Format("{}", OcioAssets[Index].AssetName));
	Entry.SetNumberField("referencerCount", Referencers.Num());
	ConfigInventory.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("projectOcioConfigCount", ProjectConfigCount);
Report.SetNumberField("unreferencedConfigCount", UnreferencedConfigCount);
Report.SetBoolField("hasDuplicateProjectConfigs", ProjectConfigCount > 1);
Report.SetArrayField("configInventory", ConfigInventory);

if (ProjectConfigCount > 1 || UnreferencedConfigCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "OCIO asset hygiene found {} project configs ({} unreferenced); consolidate to one canonical config.", ProjectConfigCount, UnreferencedConfigCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} canonical project UOpenColorIOConfiguration asset with active referencers.", ProjectConfigCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
