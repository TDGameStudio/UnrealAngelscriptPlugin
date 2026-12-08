/**
 * @version v1
 * @summary Forces an FPropertyEditorModule Details panel refresh after batch actor edits and invokes a registered UToolMenus command.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * refresh-property-editor-details-and-execute-tool-menu-command
 */
/**
 * @begin refresh-details-and-tool-menu-cmd
 * @summary Refreshes open FPropertyEditorModule Details views via NotifyCustomizationModuleChanged and executes a UToolMenus menu entry by name.
 * @topic CodeMode
 */
int32 RefreshedDetailsViews = PropertyEditorInternals::RefreshAllDetailsViews();

FName TargetMenuName = FName("LevelEditor.MainMenu.Build");
FName TargetEntryName = FName("ValidateAssets");
bool bMenuExists = ToolMenusInternals::DoesMenuExist(TargetMenuName);
bool bCommandExecuted = false;

if (bMenuExists)
{
	bCommandExecuted = ToolMenusInternals::ExecuteMenuEntry(TargetMenuName, TargetEntryName);
}
else
{
	UE_LOGFMT(LogAngelscript, Warning, "UToolMenus menu not registered: {}", TargetMenuName);
}

TArray<FName> RegisteredToolbars;
ToolMenusInternals::GetRegisteredMenuNames("LevelEditor.LevelEditorToolBar", RegisteredToolbars);

FJsonArray ToolbarNames;
for (int32 Idx = 0; Idx < RegisteredToolbars.Num() && ToolbarNames.Num() < 20; ++Idx)
{
	ToolbarNames.AddString(RegisteredToolbars[Idx].ToString());
}

FJsonObject Report;
Report.SetNumberField("refreshedDetailsViewCount", RefreshedDetailsViews);
Report.SetStringField("targetMenu", TargetMenuName.ToString());
Report.SetStringField("targetEntry", TargetEntryName.ToString());
Report.SetBoolField("menuExists", bMenuExists);
Report.SetBoolField("commandExecuted", bCommandExecuted);
Report.SetNumberField("matchedToolbarMenus", RegisteredToolbars.Num());
Report.SetArrayField("toolbarMenus", ToolbarNames);

UE_LOGFMT(LogAngelscript, Log, "Refreshed {} Details views; UToolMenus '{}.{}' executed={}.", RefreshedDetailsViews, TargetMenuName, TargetEntryName, bCommandExecuted);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
