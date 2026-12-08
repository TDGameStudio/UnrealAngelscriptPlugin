/**
 * @version v1
 * @summary Blocks changelist submission if any modified production asset introduces a hard or soft reference to Developer or Test folders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * gate-changelist-developer-folder-leakage
 */
/**
 * @begin gate-changelist-developer-folder-leakage
 * @summary Inspects hard and soft dependencies of production packages in the active changelist to forbid references into /Game/Developers/ or /Game/Tests/.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

FAssetRegistryDependencyOptions AllRefOptions;
AllRefOptions.bIncludeHardPackageReferences = true;
AllRefOptions.bIncludeSoftPackageReferences = true;
AllRefOptions.bIncludeSearchableNames = false;
AllRefOptions.bIncludeSoftManagementReferences = false;
AllRefOptions.bIncludeHardManagementReferences = false;

int32 AuditedProdPackages = 0;
FJsonArray LeakEntries;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString LongPkg;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], LongPkg))
	{
		continue;
	}

	if (!LongPkg.StartsWith("/Game/"))
	{
		continue;
	}

	if (LongPkg.StartsWith("/Game/Developers/") || LongPkg.StartsWith("/Game/Tests/") || LongPkg.StartsWith("/Game/Sandbox/"))
	{
		continue;
	}

	AuditedProdPackages += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(FName(LongPkg), AllRefOptions, Deps);

	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepPath = FString::Format("{}", Deps[DepIdx]);
		FString ForbiddenZone = "";
		if (DepPath.StartsWith("/Game/Developers/"))
		{
			ForbiddenZone = "Developers";
		}
		else if (DepPath.StartsWith("/Game/Tests/"))
		{
			ForbiddenZone = "Tests";
		}
		else if (DepPath.StartsWith("/Game/Sandbox/"))
		{
			ForbiddenZone = "Sandbox";
		}

		if (!ForbiddenZone.IsEmpty())
		{
			FJsonObject Leak;
			Leak.SetStringField("productionPackage", LongPkg);
			Leak.SetStringField("leakedDependency", DepPath);
			Leak.SetStringField("forbiddenZone", ForbiddenZone);
			LeakEntries.AddObject(Leak);
		}
	}
}

bool bGatePassed = LeakEntries.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedProductionPackages", AuditedProdPackages);
Report.SetNumberField("leakCount", LeakEntries.Num());
Report.SetArrayField("leaks", LeakEntries);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Developer-folder leakage gate blocked submit: {} production-to-dev/test references detected.", LeakEntries.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Developer-folder leakage gate passed across {} production changelist packages.", AuditedProdPackages);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
