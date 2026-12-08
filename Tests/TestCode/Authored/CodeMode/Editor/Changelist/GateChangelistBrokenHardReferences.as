/**
 * @version v1
 * @summary Detects broken or missing hard package dependencies introduced by assets in the active source control changelist.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * gate-changelist-broken-hard-references
 */
/**
 * @begin gate-changelist-broken-hard-references
 * @summary Inspects hard package dependencies for active changelist packages and reports any target package missing on disk.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

FAssetRegistryDependencyOptions HardOnlyOptions;
HardOnlyOptions.bIncludeHardPackageReferences = true;
HardOnlyOptions.bIncludeSoftPackageReferences = false;
HardOnlyOptions.bIncludeSearchableNames = false;
HardOnlyOptions.bIncludeSoftManagementReferences = false;
HardOnlyOptions.bIncludeHardManagementReferences = false;

int32 AuditedPackages = 0;
int32 TotalHardEdges = 0;
FJsonArray BrokenLinks;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString LongPackageName;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], LongPackageName))
	{
		continue;
	}

	if (!LongPackageName.StartsWith("/Game/"))
	{
		continue;
	}

	AuditedPackages += 1;
	TArray<FName> HardDeps;
	IAssetRegistry::GetDependencies(FName(LongPackageName), HardOnlyOptions, HardDeps);

	for (int32 DepIdx = 0; DepIdx < HardDeps.Num(); ++DepIdx)
	{
		FString DepPath = FString::Format("{}", HardDeps[DepIdx]);
		TotalHardEdges += 1;
		if (DepPath.StartsWith("/Script/") || DepPath.StartsWith("/Temp/"))
		{
			continue;
		}

		if (!FPackageName::DoesPackageExist(DepPath))
		{
			FJsonObject Broken;
			Broken.SetStringField("sourcePackage", LongPackageName);
			Broken.SetStringField("missingDependency", DepPath);
			Broken.SetStringField("severity", "Error");
			BrokenLinks.AddObject(Broken);
		}
	}
}

bool bGatePassed = BrokenLinks.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedPackages", AuditedPackages);
Report.SetNumberField("totalHardEdges", TotalHardEdges);
Report.SetNumberField("brokenReferenceCount", BrokenLinks.Num());
Report.SetArrayField("brokenLinks", BrokenLinks);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Changelist hard-reference gate blocked submit: {} missing package targets detected.", BrokenLinks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Changelist hard-reference gate passed: all {} edges resolved across {} packages.", TotalHardEdges, AuditedPackages);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
