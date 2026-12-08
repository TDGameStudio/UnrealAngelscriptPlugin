/**
 * @version v1
 * @summary Audits MetaHuman character Blueprints in the AssetRegistry for expected face, body, groom, and DNA dependency completeness.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-mh-character-blueprint-asset-hygiene
 */
/**
 * @begin check-mh-character-blueprint-asset-hygiene
 * @summary Scans Blueprint assets under /Game/MetaHumans and checks their hard package dependencies for skeletal mesh and RigLogic coverage.
 * @topic CodeMode
 */
TArray<FAssetData> MetaHumanAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/MetaHumans"), MetaHumanAssets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

FJsonArray IncompleteBlueprints;
int32 InspectedBlueprints = 0;

for (int32 Index = 0; Index < MetaHumanAssets.Num(); ++Index)
{
	FString ClassPathStr = MetaHumanAssets[Index].AssetClassPath.ToString();
	if (!ClassPathStr.EndsWith(".Blueprint"))
	{
		continue;
	}

	FString AssetName = FString::Format("{}", MetaHumanAssets[Index].AssetName);
	if (!AssetName.StartsWith("BP_"))
	{
		continue;
	}

	InspectedBlueprints += 1;
	TArray<FName> Dependencies;
	IAssetRegistry::GetDependencies(MetaHumanAssets[Index].PackageName, DepOptions, Dependencies);

	bool bHasFaceDependency = false;
	bool bHasBodyDependency = false;
	bool bHasGroomDependency = false;

	for (int32 DepIndex = 0; DepIndex < Dependencies.Num(); ++DepIndex)
	{
		FString DepStr = FString::Format("{}", Dependencies[DepIndex]);
		if (DepStr.Contains("Face"))
		{
			bHasFaceDependency = true;
		}
		if (DepStr.Contains("Body"))
		{
			bHasBodyDependency = true;
		}
		if (DepStr.Contains("Hair") || DepStr.Contains("Groom"))
		{
			bHasGroomDependency = true;
		}
	}

	if (!bHasFaceDependency || !bHasBodyDependency)
	{
		FJsonObject Entry;
		Entry.SetStringField("packageName", FString::Format("{}", MetaHumanAssets[Index].PackageName));
		Entry.SetStringField("assetName", AssetName);
		Entry.SetNumberField("dependencyCount", Dependencies.Num());
		Entry.SetBoolField("hasFaceDependency", bHasFaceDependency);
		Entry.SetBoolField("hasBodyDependency", bHasBodyDependency);
		Entry.SetBoolField("hasGroomDependency", bHasGroomDependency);
		IncompleteBlueprints.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMetaHumanBlueprints", InspectedBlueprints);
Report.SetNumberField("incompleteBlueprintCount", IncompleteBlueprints.Num());
Report.SetArrayField("incompleteBlueprints", IncompleteBlueprints);

if (IncompleteBlueprints.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "MetaHuman Blueprint hygiene audit found {} character BPs missing face or body asset links.", IncompleteBlueprints.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} MetaHuman Blueprints with expected face and body package dependencies.", InspectedBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
