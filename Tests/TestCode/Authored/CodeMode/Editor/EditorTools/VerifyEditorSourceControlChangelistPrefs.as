/**
 * @version v1
 * @summary Verifies ISourceControlModule provider connection, changelist support, and automatic checkout preferences against team workflow standards.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * verify-editor-source-control-and-changelist-prefs
 */
/**
 * @begin verify-editor-source-control-and-changelist-prefs
 * @summary Checks active source control provider availability, changelist capability, and UEditorLoadingSavingSettings checkout prompts.
 * @topic CodeMode
 */
FSourceControlProviderSummary Provider = SourceControl::GetProviderSummary();
UEditorLoadingSavingSettings SaveSettings = UEditorLoadingSavingSettings::GetDefaultObject();

FJsonArray Violations;

if (!Provider.bIsEnabled || !Provider.bIsAvailable)
{
	FJsonObject Item;
	Item.SetStringField("check", "ProviderConnection");
	Item.SetStringField("providerName", Provider.ProviderName);
	Item.SetStringField("issue", "Source control provider is disabled or disconnected");
	Violations.AddObject(Item);
}

if (!Provider.bUsesChangelists)
{
	FJsonObject Item;
	Item.SetStringField("check", "ChangelistSupport");
	Item.SetStringField("providerName", Provider.ProviderName);
	Item.SetStringField("issue", "Active source control provider does not expose changelists");
	Violations.AddObject(Item);
}

bool bPromptCheckout = SaveSettings != nullptr && SaveSettings.bPromptForCheckoutOnAssetModification;
bool bAutoAddNewFiles = SaveSettings != nullptr && SaveSettings.bSCCAutoAddNewFiles;

if (!bPromptCheckout)
{
	FJsonObject Item;
	Item.SetStringField("check", "PromptForCheckoutOnAssetModification");
	Item.SetStringField("issue", "Disabled checkout prompt risks silent local writable asset edits");
	Violations.AddObject(Item);
}

if (!bAutoAddNewFiles)
{
	FJsonObject Item;
	Item.SetStringField("check", "SCCAutoAddNewFiles");
	Item.SetStringField("issue", "Auto-add for new assets is disabled; new files may be omitted from changelists");
	Violations.AddObject(Item);
}

bool bCompliant = Violations.Num() == 0;
FJsonObject Report;
Report.SetBoolField("sourceControlCompliant", bCompliant);
Report.SetStringField("providerName", Provider.ProviderName);
Report.SetBoolField("isEnabled", Provider.bIsEnabled);
Report.SetBoolField("isAvailable", Provider.bIsAvailable);
Report.SetBoolField("usesChangelists", Provider.bUsesChangelists);
Report.SetBoolField("promptForCheckoutOnModify", bPromptCheckout);
Report.SetBoolField("sccAutoAddNewFiles", bAutoAddNewFiles);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (!bCompliant)
{
	UE_LOGFMT(LogAngelscript, Warning, "Source control preference audit found {} workflow deviations (provider={}).", Violations.Num(), Provider.ProviderName);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Source control preferences verified for provider '{}'.", Provider.ProviderName);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
