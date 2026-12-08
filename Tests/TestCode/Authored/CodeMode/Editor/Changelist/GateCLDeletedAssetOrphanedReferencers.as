/**
 * @version v1
 * @summary Detects surviving non-deleted assets that still reference packages marked for deletion in the active changelist.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * gate-cl-deleted-asset-orphaned-referencers
 */
/**
 * @begin gate-cl-deleted-asset-orphaned-referencers
 * @summary Collects files marked for delete in the active changelist and queries 3-arg IAssetRegistry::GetReferencers to catch dangling consumers.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

TSet<FString> DeletedPackages;
for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString DiskPath = ChangelistFiles[FileIdx];
	FSourceControlFileStatus State = SourceControl::GetFileState(DiskPath);
	if (!State.bIsDeleted)
	{
		continue;
	}

	FString LongPkg;
	if (FPackageName::TryConvertFilenameToLongPackageName(DiskPath, LongPkg))
	{
		DeletedPackages.Add(LongPkg);
	}
}

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;
RefOptions.bIncludeSearchableNames = false;
RefOptions.bIncludeSoftManagementReferences = false;
RefOptions.bIncludeHardManagementReferences = false;

FJsonArray BrokenConsumers;
int32 TotalOrphanEdges = 0;

for (FString DeletedPkg : DeletedPackages)
{
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(FName(DeletedPkg), RefOptions, Referencers);

	FJsonArray SurvivingRefs;
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		FString RefPkg = FString::Format("{}", Referencers[RefIdx]);
		if (DeletedPackages.Contains(RefPkg))
		{
			continue;
		}
		SurvivingRefs.AddString(RefPkg);
		TotalOrphanEdges += 1;
	}

	if (SurvivingRefs.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("deletedPackage", DeletedPkg);
		Entry.SetNumberField("survivingReferencerCount", SurvivingRefs.Num());
		Entry.SetArrayField("survivingReferencers", SurvivingRefs);
		BrokenConsumers.AddObject(Entry);
	}
}

bool bGatePassed = BrokenConsumers.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("deletedPackagesInCl", DeletedPackages.Num());
Report.SetNumberField("packagesWithSurvivingReferencers", BrokenConsumers.Num());
Report.SetNumberField("totalOrphanEdges", TotalOrphanEdges);
Report.SetArrayField("brokenConsumers", BrokenConsumers);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Delete-safety gate blocked submit: {} deleted assets still have {} live referencers.", BrokenConsumers.Num(), TotalOrphanEdges);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Delete-safety gate passed for all {} deleted packages.", DeletedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
