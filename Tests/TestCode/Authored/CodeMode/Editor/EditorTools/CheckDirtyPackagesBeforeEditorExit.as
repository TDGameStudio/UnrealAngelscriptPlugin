/**
 * @version v1
 * @summary Performs a read-only pre-flight audit of all dirty editor packages cross-checked against source control checkout state before closing or switching levels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-dirty-packages-before-editor-exit
 */
/**
 * @begin check-dirty-packages-before-editor-exit
 * @summary Lists dirty content and map packages via FEditorFileUtils and flags any unsaved asset that is not checked out in source control.
 * @topic CodeMode
 */
TArray<FString> DirtyPackages;
EditorFileUtils::GetDirtyContentPackages(DirtyPackages);

TArray<FString> DirtyWorlds;
EditorFileUtils::GetDirtyWorldPackages(DirtyWorlds);
for (int32 Index = 0; Index < DirtyWorlds.Num(); ++Index)
{
	DirtyPackages.Add(DirtyWorlds[Index]);
}

bool bSourceControlEnabled = SourceControl::IsEnabled();
FJsonArray UncheckedOutDirty;
FJsonArray CheckedOutDirty;

for (int32 Index = 0; Index < DirtyPackages.Num(); ++Index)
{
	FString Pkg = DirtyPackages[Index];
	if (!bSourceControlEnabled)
	{
		UncheckedOutDirty.AddString(Pkg);
		continue;
	}

	FSourceControlFileState State;
	if (SourceControl::GetFileState(Pkg, State) && (State.bIsCheckedOut || State.bIsAdded))
	{
		CheckedOutDirty.AddString(Pkg);
	}
	else
	{
		UncheckedOutDirty.AddString(Pkg);
		UE_LOGFMT(LogAngelscript, Warning, "Dirty package is not checked out in source control: {}", Pkg);
	}
}

FJsonObject Report;
Report.SetBoolField("sourceControlEnabled", bSourceControlEnabled);
Report.SetNumberField("totalDirtyPackages", DirtyPackages.Num());
Report.SetNumberField("checkedOutDirtyCount", CheckedOutDirty.Num());
Report.SetNumberField("uncheckedOutDirtyCount", UncheckedOutDirty.Num());
Report.SetArrayField("uncheckedOutDirty", UncheckedOutDirty);

UE_LOGFMT(LogAngelscript, Log, "Pre-exit dirty audit: {} dirty packages ({} not checked out).", DirtyPackages.Num(), UncheckedOutDirty.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
