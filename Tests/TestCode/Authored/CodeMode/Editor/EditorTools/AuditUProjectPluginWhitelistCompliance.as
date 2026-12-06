/**
 * @version v1
 * @summary Parses the project .uproject descriptor to audit enabled plugins against an approved release whitelist and flag unapproved additions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-uproject-plugin-whitelist-compliance
 */
/**
 * @begin audit-uproject-plugin-whitelist-compliance
 * @summary Reads the .uproject JSON file via FFileHelper, extracts enabled Plugins entries, and flags any plugin outside the approved whitelist.
 * @topic CodeMode
 */
FString UProjectPath = FPaths::GetProjectFilePath();
FString JsonText;
bool bLoaded = FFileHelper::LoadFileToString(JsonText, UProjectPath);

TArray<FString> ApprovedPlugins;
ApprovedPlugins.Add("Angelscript");
ApprovedPlugins.Add("EnhancedInput");
ApprovedPlugins.Add("GameplayAbilities");
ApprovedPlugins.Add("CommonUI");
ApprovedPlugins.Add("Niagara");
ApprovedPlugins.Add("ModelingToolsEditorMode");
ApprovedPlugins.Add("VisualStudioTools");

FJsonArray EnabledList;
FJsonArray UnapprovedPlugins;

if (bLoaded)
{
	TArray<FString> Lines;
	JsonText.ParseIntoArrayLines(Lines, true);
	FString CurrentName = "";
	bool bCurrentEnabled = false;
	bool bInPluginObj = false;

	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		FString Line = Lines[i].TrimStartAndEnd();
		if (Line.Contains("\"Name\""))
		{
			bInPluginObj = true;
			int32 Colon = Line.Find(":");
			if (Colon > 0)
			{
				CurrentName = Line.RightChop(Colon + 1).Replace("\"", "").Replace(",", "").TrimStartAndEnd();
			}
		}
		else if (bInPluginObj && Line.Contains("\"Enabled\""))
		{
			bCurrentEnabled = Line.Contains("true");
		}
		else if (bInPluginObj && Line.StartsWith("}"))
		{
			if (bCurrentEnabled && !CurrentName.IsEmpty())
			{
				EnabledList.AddString(CurrentName);
				if (!ApprovedPlugins.Contains(CurrentName))
				{
					UnapprovedPlugins.AddString(CurrentName);
				}
			}
			CurrentName = "";
			bCurrentEnabled = false;
			bInPluginObj = false;
		}
	}
}

FJsonObject Report;
Report.SetBoolField("uprojectLoaded", bLoaded);
Report.SetBoolField("passed", bLoaded && UnapprovedPlugins.Num() == 0);
Report.SetStringField("uprojectPath", UProjectPath);
Report.SetNumberField("enabledPluginCount", EnabledList.Num());
Report.SetNumberField("unapprovedCount", UnapprovedPlugins.Num());
Report.SetArrayField("unapprovedPlugins", UnapprovedPlugins);

Log(f"Audited .uproject plugin whitelist: {EnabledList.Num()} enabled, {UnapprovedPlugins.Num()} unapproved.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
