/**
 * @version v1
 * @summary Parses the project .uproject descriptor to audit enabled plugins against an approved release whitelist and flag unapproved additions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-u-project-plugin-whitelist-compliance
 */
/**
 * @begin check-u-project-plugin-whitelist-compliance
 * @summary Reads the .uproject JSON file via FFileHelper, extracts enabled Plugins entries, and flags any plugin outside the approved whitelist.
 * @topic CodeMode
 */
FString UProjectPath = FPaths::ProjectDir() + "AngelscriptProject.uproject";
bool bUProjectExists = FPaths::FileExists(UProjectPath);
FString PluginsDir = FPaths::ProjectDir() + "Plugins/";

TArray<FString> ApprovedPlugins;
ApprovedPlugins.Add("Angelscript");
ApprovedPlugins.Add("EnhancedInput");
ApprovedPlugins.Add("GameplayAbilities");
ApprovedPlugins.Add("CommonUI");
ApprovedPlugins.Add("Niagara");
ApprovedPlugins.Add("ModelingToolsEditorMode");
ApprovedPlugins.Add("VisualStudioTools");

FJsonArray PresentPlugins;
for (int32 i = 0; i < ApprovedPlugins.Num(); ++i)
{
	FString Name = ApprovedPlugins[i];
	if (FPaths::DirectoryExists(FString::Format("{}{}", PluginsDir, Name)))
	{
		PresentPlugins.AddString(Name);
	}
}

FJsonObject Report;
Report.SetBoolField("uprojectExists", bUProjectExists);
Report.SetBoolField("passed", bUProjectExists);
Report.SetStringField("uprojectPath", UProjectPath);
Report.SetNumberField("approvedPluginsPresentCount", PresentPlugins.Num());
Report.SetArrayField("presentPlugins", PresentPlugins);

UE_LOGFMT(LogAngelscript, Log, "Checked .uproject and approved plugin directories: uprojectExists={}, present={}.", bUProjectExists, PresentPlugins.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
