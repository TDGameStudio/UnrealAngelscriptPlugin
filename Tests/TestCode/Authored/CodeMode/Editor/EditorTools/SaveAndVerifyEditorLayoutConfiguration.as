/**
 * @version v1
 * @summary Saves the active FGlobalTabmanager editor layout configuration and verifies the serialized layout file exists and is non-empty.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * save-and-verify-editor-layout-configuration
 */
/**
 * @begin save-and-verify-editor-layout-configuration
 * @summary Persists the active Unreal Editor tab layout via EditorTabManager::SaveCurrentLayout and verifies the saved JSON payload on disk.
 * @topic CodeMode
 */
FString LayoutExportPath = FString::Format("{}Config/CodeModeVerifiedLayout.json", FPaths::ProjectSavedDir());
bool bSaved = EditorTabManager::SaveCurrentLayoutToFile(LayoutExportPath);

FString LayoutContents;
bool bReadBack = bSaved && FFileHelper::LoadFileToString(LayoutContents, LayoutExportPath);
bool bValidJsonStructure = bReadBack && LayoutContents.Contains("Type") && LayoutContents.Contains("PrimaryAreaIndex");

if (!bValidJsonStructure)
{
	UE_LOGFMT(LogAngelscript, Warning, "Saved editor layout failed structural verification at {}.", LayoutExportPath);
}

FJsonObject Report;
Report.SetStringField("layoutFilePath", LayoutExportPath);
Report.SetBoolField("saved", bSaved);
Report.SetBoolField("readBackSucceeded", bReadBack);
Report.SetBoolField("validLayoutStructure", bValidJsonStructure);
Report.SetNumberField("serializedCharCount", LayoutContents.Len());

UE_LOGFMT(LogAngelscript, Log, "Editor layout save verified={} ({} chars) at {}.", bValidJsonStructure, LayoutContents.Len(), LayoutExportPath);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
