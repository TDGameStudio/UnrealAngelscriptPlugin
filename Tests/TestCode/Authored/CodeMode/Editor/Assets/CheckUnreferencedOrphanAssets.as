/**
 * @version v1
 * @summary Scan a content folder via AssetRegistry and detect unreferenced orphan assets that have no incoming package referencers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-unreferenced-orphan-assets
 */
/**
 * @begin check-unreferenced-orphan-assets
 * @summary Query assets under /Game/Art and flag any package with zero hard or soft referencers outside itself.
 * @topic CodeMode
 */
if (IAssetRegistry::IsLoadingAssets())
{
	UE_LOGFMT(LogAngelscript, Warning, "AssetRegistry is still discovering assets; orphan results may be incomplete.");
}

TArray<FAssetData> CandidateAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art"), CandidateAssets, true, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;
RefOptions.bIncludeSearchableNames = false;
RefOptions.bIncludeHardManagementReferences = true;
RefOptions.bIncludeSoftManagementReferences = true;

FJsonArray OrphanPaths;
int32 ReferencedCount = 0;

for (int32 Index = 0; Index < CandidateAssets.Num(); ++Index)
{
	FAssetData Asset = CandidateAssets[Index];
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);

	int32 ExternalRefCount = 0;
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		if (Referencers[RefIdx] != Asset.PackageName)
		{
			ExternalRefCount += 1;
		}
	}

	if (ExternalRefCount == 0)
	{
		OrphanPaths.AddString(Asset.GetObjectPathString());
		UE_LOGFMT(LogAngelscript, Warning, "Orphan asset with no referencers: {}", Asset.GetObjectPathString());
	}
	else
	{
		ReferencedCount += 1;
	}
}

FJsonObject Report;
Report.SetStringField("scanRoot", "/Game/Art");
Report.SetNumberField("scannedAssets", CandidateAssets.Num());
Report.SetNumberField("referencedAssets", ReferencedCount);
Report.SetNumberField("orphanCount", OrphanPaths.Num());
Report.SetArrayField("orphanAssets", OrphanPaths);

UE_LOGFMT(LogAngelscript, Log, "Orphan audit under /Game/Art found {} unreferenced assets out of {}.", OrphanPaths.Num(), CandidateAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
