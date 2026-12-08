/**
 * @version v1
 * @summary Audit master Materials and MaterialInstanceConstant assets using FARFilter to separate unused masters from unused instances.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-unused-materials-and-instances
 */
/**
 * @begin check-unused-materials-and-instances
 * @summary Filter Material and MaterialInstanceConstant assets under /Game/Materials and report zero-referencer entries by type.
 * @topic CodeMode
 */
FARFilter Filter;
Filter.bRecursivePaths = true;
Filter.PackagePaths.Add(FName("/Game/Materials"));
Filter.ClassPaths.Add(FTopLevelAssetPath("/Script/Engine.Material"));
Filter.ClassPaths.Add(FTopLevelAssetPath("/Script/Engine.MaterialInstanceConstant"));

TArray<FAssetData> MaterialAssets;
IAssetRegistry::GetAssets(Filter, MaterialAssets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FTopLevelAssetPath MasterClassPath("/Script/Engine.Material");
FJsonArray UnusedMasters;
FJsonArray UnusedInstances;

for (int32 Index = 0; Index < MaterialAssets.Num(); ++Index)
{
	FAssetData Asset = MaterialAssets[Index];
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);
	if (Referencers.Num() > 0)
	{
		continue;
	}

	if (Asset.AssetClassPath == MasterClassPath)
	{
		UnusedMasters.AddString(Asset.GetObjectPathString());
	}
	else
	{
		UnusedInstances.AddString(Asset.GetObjectPathString());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMaterials", MaterialAssets.Num());
Report.SetNumberField("unusedMasterCount", UnusedMasters.Num());
Report.SetNumberField("unusedInstanceCount", UnusedInstances.Num());
Report.SetArrayField("unusedMasters", UnusedMasters);
Report.SetArrayField("unusedInstances", UnusedInstances);

UE_LOGFMT(LogAngelscript, Log, "Material audit finished: {} unused masters, {} unused instances.", UnusedMasters.Num(), UnusedInstances.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
