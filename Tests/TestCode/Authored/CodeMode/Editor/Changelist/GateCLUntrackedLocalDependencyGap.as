/**
 * @version v1
 * @summary Verifies that every local newly created asset referenced by active changelist files is marked for add in source control.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * gate-cl-untracked-local-dependency-gap
 */
/**
 * @begin gate-cl-untracked-local-dependency-gap
 * @summary Traverses direct dependencies of active changelist packages and flags any dependency file that exists locally but is not tracked in source control.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeSoftManagementReferences = false;
DepOptions.bIncludeHardManagementReferences = false;

TSet<FString> CheckedDepPackages;
FJsonArray UntrackedDeps;
int32 AuditedSources = 0;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString SourcePkg;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], SourcePkg))
	{
		continue;
	}

	if (!SourcePkg.StartsWith("/Game/"))
	{
		continue;
	}

	AuditedSources += 1;
	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(FName(SourcePkg), DepOptions, DirectDeps);

	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FString DepPkg = FString::Format("{}", DirectDeps[DepIdx]);
		if (!DepPkg.StartsWith("/Game/") || CheckedDepPackages.Contains(DepPkg))
		{
			continue;
		}
		CheckedDepPackages.Add(DepPkg);

		FString DepDiskPath;
		if (!FPackageName::TryConvertLongPackageNameToFilename(DepPkg, DepDiskPath, ".uasset"))
		{
			continue;
		}

		FSourceControlFileStatus State = SourceControl::GetFileState(DepDiskPath);
		if (!State.bIsSourceControlled && !State.bIsAdded)
		{
			FJsonObject Gap;
			Gap.SetStringField("referencedBy", SourcePkg);
			Gap.SetStringField("untrackedPackage", DepPkg);
			Gap.SetStringField("localDiskPath", DepDiskPath);
			Gap.SetBoolField("isUnknownToVcs", State.bIsUnknown);
			UntrackedDeps.AddObject(Gap);
		}
	}
}

bool bGatePassed = UntrackedDeps.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedSourcePackages", AuditedSources);
Report.SetNumberField("uniqueDependenciesChecked", CheckedDepPackages.Num());
Report.SetNumberField("untrackedDependencyCount", UntrackedDeps.Num());
Report.SetArrayField("untrackedDependencies", UntrackedDeps);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Untracked dependency gate blocked submit: {} referenced local assets are missing from source control.", UntrackedDeps.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Untracked dependency gate passed: all {} direct dependencies are tracked.", CheckedDepPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
