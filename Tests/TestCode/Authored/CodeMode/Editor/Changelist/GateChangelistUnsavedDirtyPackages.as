/**
 * @version v1
 * @summary Cross-references active changelist files against unsaved dirty content and world packages in memory before submission.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * gate-changelist-unsaved-dirty-packages
 */
/**
 * @begin gate-changelist-unsaved-dirty-packages
 * @summary Detects dirty in-memory packages that overlap with or sit outside the active changelist so unsaved edits are never omitted from submit.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

TSet<FString> ChangelistPackages;
for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString LongPkg;
	if (FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], LongPkg))
	{
		ChangelistPackages.Add(LongPkg);
	}
}

TArray<UPackage> DirtyContent;
TArray<UPackage> DirtyWorlds;
FEditorFileUtils::GetDirtyContentPackages(DirtyContent);
FEditorFileUtils::GetDirtyWorldPackages(DirtyWorlds);

FJsonArray DirtyInChangelist;
FJsonArray DirtyOutsideChangelist;

for (int32 Idx = 0; Idx < DirtyContent.Num(); ++Idx)
{
	UPackage Pkg = DirtyContent[Idx];
	if (Pkg == nullptr)
	{
		continue;
	}
	FString PkgName = Pkg.GetName();
	FJsonObject Entry;
	Entry.SetStringField("packageName", PkgName);
	Entry.SetStringField("packageKind", "Content");

	if (ChangelistPackages.Contains(PkgName))
	{
		DirtyInChangelist.AddObject(Entry);
	}
	else
	{
		DirtyOutsideChangelist.AddObject(Entry);
	}
}

for (int32 Idx = 0; Idx < DirtyWorlds.Num(); ++Idx)
{
	UPackage Pkg = DirtyWorlds[Idx];
	if (Pkg == nullptr)
	{
		continue;
	}
	FString PkgName = Pkg.GetName();
	FJsonObject Entry;
	Entry.SetStringField("packageName", PkgName);
	Entry.SetStringField("packageKind", "World");

	if (ChangelistPackages.Contains(PkgName))
	{
		DirtyInChangelist.AddObject(Entry);
	}
	else
	{
		DirtyOutsideChangelist.AddObject(Entry);
	}
}

bool bGatePassed = DirtyInChangelist.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("changelistPackageCount", ChangelistPackages.Num());
Report.SetNumberField("dirtyInChangelistCount", DirtyInChangelist.Num());
Report.SetNumberField("dirtyOutsideChangelistCount", DirtyOutsideChangelist.Num());
Report.SetArrayField("dirtyInChangelist", DirtyInChangelist);
Report.SetArrayField("dirtyOutsideChangelist", DirtyOutsideChangelist);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Dirty-package gate blocked submit: {} changelist packages have unsaved in-memory changes.", DirtyInChangelist.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Dirty-package gate passed: all {} changelist packages are flushed to disk ({} unrelated dirty).", ChangelistPackages.Num(), DirtyOutsideChangelist.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
