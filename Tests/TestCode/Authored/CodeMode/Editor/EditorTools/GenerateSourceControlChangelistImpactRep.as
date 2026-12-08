/**
 * @version v1
 * @summary Calculates the reverse-referencer blast radius for all locally modified source control assets before submitting a changelist.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * generate-source-control-changelist-impact-report
 */
/**
 * @begin generate-source-control-changelist-impact-report
 * @summary Collects locally modified, added, or deleted packages from ISourceControlModule and traces reverse AssetRegistry referencers for impact analysis.
 * @topic CodeMode
 */
if (!SourceControl::IsEnabled())
{
	Throw("Source control must be enabled to compute changelist impact.");
}

TArray<FString> ModifiedPackages;
SourceControl::GetLocallyModifiedPackages(ModifiedPackages);

TSet<FName> UniqueImpactedReferencers;
FJsonArray PerAssetImpact;

for (int32 Index = 0; Index < ModifiedPackages.Num(); ++Index)
{
	FString PkgStr = ModifiedPackages[Index];
	FName PkgName = FName(PkgStr);

	FAssetRegistryDependencyOptions DepOptions;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(PkgName, DepOptions, Referencers);

	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		UniqueImpactedReferencers.Add(Referencers[RefIdx]);
	}

	FJsonObject Entry;
	Entry.SetStringField("package", PkgStr);
	Entry.SetNumberField("directReferencers", Referencers.Num());
	Entry.SetBoolField("highBlastRadius", Referencers.Num() >= 20);
	PerAssetImpact.AddObject(Entry);

	if (Referencers.Num() >= 20)
	{
		UE_LOGFMT(LogAngelscript, Warning, "High blast radius modification: {} is referenced by {} packages.", PkgStr, Referencers.Num());
	}
}

FJsonObject Report;
Report.SetNumberField("modifiedPackageCount", ModifiedPackages.Num());
Report.SetNumberField("uniqueImpactedReferencers", UniqueImpactedReferencers.Num());
Report.SetArrayField("modifiedAssets", PerAssetImpact);

UE_LOGFMT(LogAngelscript, Log, "Changelist impact report: {} modified packages impact {} unique referencers.", ModifiedPackages.Num(), UniqueImpactedReferencers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
