/**
 * @summary Filters dirty content and world packages via FEditorFileUtils, excludes transient or temp paths, and batch-saves eligible packages cleanly.
 * @topic CodeMode, EditorHost, Editor, EditorTools, CodeModeEditor, Status:PendingBind, Fixture:EditorSceneLevel, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:EditorWorkflow
 */

/**
 * @begin batch-save-dirty-packages-with-filter
 * @summary Gathers dirty content and map packages via FEditorFileUtils, skips /Temp/ or autosave entries, and saves eligible packages in one batch.
 * @topic CodeMode
 */
TArray<FString> DirtyContent;
TArray<FString> DirtyWorlds;
EditorFileUtils::GetDirtyContentPackages(DirtyContent);
EditorFileUtils::GetDirtyWorldPackages(DirtyWorlds);

TArray<FString> EligiblePackages;
FJsonArray SkippedPackages;

for (int32 Index = 0; Index < DirtyContent.Num(); ++Index)
{
	FString Pkg = DirtyContent[Index];
	if (Pkg.StartsWith("/Temp/") || Pkg.Contains("_Auto"))
	{
		SkippedPackages.AddString(Pkg);
		continue;
	}
	EligiblePackages.Add(Pkg);
}

for (int32 Index = 0; Index < DirtyWorlds.Num(); ++Index)
{
	FString Pkg = DirtyWorlds[Index];
	if (Pkg.StartsWith("/Temp/") || Pkg.Contains("Untitled"))
	{
		SkippedPackages.AddString(Pkg);
		continue;
	}
	EligiblePackages.Add(Pkg);
}

bool bSavedAll = true;
if (EligiblePackages.Num() > 0)
{
	bSavedAll = EditorFileUtils::SavePackages(EligiblePackages, false);
}

FJsonObject Report;
Report.SetNumberField("dirtyContentCount", DirtyContent.Num());
Report.SetNumberField("dirtyWorldCount", DirtyWorlds.Num());
Report.SetNumberField("eligibleSavedCount", EligiblePackages.Num());
Report.SetNumberField("skippedCount", SkippedPackages.Num());
Report.SetBoolField("saveSucceeded", bSavedAll);
Report.SetArrayField("skippedPackages", SkippedPackages);

UE_LOGFMT(LogAngelscript, Log, "Batch save processed {} eligible dirty packages (skipped={}, ok={}).", EligiblePackages.Num(), SkippedPackages.Num(), bSavedAll);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
