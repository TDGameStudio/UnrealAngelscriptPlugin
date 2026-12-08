/**
 * @version v1
 * @summary Audits Blueprint packages under /Game/Blueprints/ to ensure none hold direct hard dependencies on world map packages under /Game/Maps/.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-blueprint-to-map-illegal-references
 */
/**
 * @begin check-blueprint-to-map-illegal-references
 * @summary Cross-references /Game/Blueprints/ dependencies against the set of World map packages to catch unintended level cook pull-ins.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> WorldAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("World")), WorldAssets);

TSet<FName> WorldPackages;
for (int32 WorldIdx = 0; WorldIdx < WorldAssets.Num(); ++WorldIdx)
{
	WorldPackages.Add(WorldAssets[WorldIdx].PackageName);
}

TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Blueprints"), BlueprintAssets, true);

TSet<FName> CheckedBlueprints;
FJsonArray IllegalMapRefs;

for (int32 BpIdx = 0; BpIdx < BlueprintAssets.Num(); ++BpIdx)
{
	FName BpPkg = BlueprintAssets[BpIdx].PackageName;
	if (CheckedBlueprints.Contains(BpPkg))
	{
		continue;
	}
	CheckedBlueprints.Add(BpPkg);

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(BpPkg, DepOptions, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FName DepPkg = Deps[DepIdx];
		if (WorldPackages.Contains(DepPkg))
		{
			FJsonObject Violation;
			Violation.SetStringField("blueprintPackage", FString::Format("{}", BpPkg));
			Violation.SetStringField("referencedMapPackage", FString::Format("{}", DepPkg));
			IllegalMapRefs.AddObject(Violation);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("knownWorldPackages", WorldPackages.Num());
Report.SetNumberField("blueprintsAudited", CheckedBlueprints.Num());
Report.SetNumberField("illegalMapReferenceCount", IllegalMapRefs.Num());
Report.SetArrayField("illegalReferences", IllegalMapRefs);

if (IllegalMapRefs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Blueprint-to-Map hard references that risk pulling full levels into cook.", IllegalMapRefs.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} Blueprint packages hold zero direct references to World maps.", CheckedBlueprints.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
