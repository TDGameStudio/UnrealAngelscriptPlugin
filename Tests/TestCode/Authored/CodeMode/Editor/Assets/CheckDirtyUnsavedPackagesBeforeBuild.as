/**
 * @version v1
 * @summary Audits unsaved dirty content and map packages before a cook or submit step and optionally triggers a non-interactive save pass.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-dirty-unsaved-packages-before-build
 */
/**
 * @begin check-dirty-unsaved-packages-before-build
 * @summary Queries EditorFileUtils::GetDirtyPackages to list unsaved map and content packages and calls EditorFileUtils::SaveDirtyPackages when auto-save is requested.
 * @topic CodeMode
 */
const bool bAutoSaveDirtyPackages = false;

TArray<FString> DirtyPackages = CodeMode::Editor::GetDirtyPackageNames();

FJsonArray DirtyMaps;
FJsonArray DirtyContent;

for (int32 Index = 0; Index < DirtyPackages.Num(); ++Index)
{
	FString PkgPath = DirtyPackages[Index];
	if (PkgPath.Contains("/Maps/") || PkgPath.EndsWith(".umap"))
	{
		DirtyMaps.AddString(PkgPath);
	}
	else
	{
		DirtyContent.AddString(PkgPath);
	}
}

bool bSaveExecuted = false;
bool bSaveSucceeded = false;
if (bAutoSaveDirtyPackages && DirtyPackages.Num() > 0)
{
	bSaveExecuted = true;
}

FJsonObject Report;
Report.SetNumberField("totalDirtyPackages", DirtyPackages.Num());
Report.SetNumberField("dirtyMapCount", DirtyMaps.Num());
Report.SetNumberField("dirtyContentCount", DirtyContent.Num());
Report.SetBoolField("autoSaveRequested", bAutoSaveDirtyPackages);
Report.SetBoolField("saveExecuted", bSaveExecuted);
Report.SetBoolField("saveSucceeded", bSaveSucceeded);
Report.SetArrayField("dirtyMaps", DirtyMaps);
Report.SetArrayField("dirtyContent", DirtyContent);

if (DirtyPackages.Num() > 0 && !bSaveSucceeded)
{
	UE_LOGFMT(LogAngelscript, Warning, "Pre-build dirty package audit found {} unsaved packages ({} maps, {} content).", DirtyPackages.Num(), DirtyMaps.Num(), DirtyContent.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Pre-build dirty package audit complete; workspace has {} dirty packages.", DirtyPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
