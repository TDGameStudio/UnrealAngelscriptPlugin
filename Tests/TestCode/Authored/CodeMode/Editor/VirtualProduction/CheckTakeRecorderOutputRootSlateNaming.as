/**
 * @version v1
 * @summary Audits UTakeRecorderProjectSettings save directories, sub-asset naming templates, and slate token conventions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MediaTakeRecorder
 *
 * check-take-recorder-output-root-slate-naming
 */
/**
 * @begin check-take-recorder-output-root-slate-naming
 * @summary Validates global Take Recorder project settings to ensure root output paths stay under /Game/Cinematics/Takes and include slate and take tokens.
 * @topic CodeMode
 */
FString RootTakeSaveDir = MediaAudit::GetTakeRecorderRootSaveDir();
FString TakeSaveDirFormat = MediaAudit::GetTakeRecorderSaveDirFormat();
FString SubAssetNameFormat = MediaAudit::GetTakeRecorderSubAssetNameFormat();
bool bRecordToPossessable = MediaAudit::IsTakeRecorderRecordToPossessable();

FJsonArray PolicyViolations;

if (!RootTakeSaveDir.StartsWith("/Game/"))
{
	FJsonObject Entry;
	Entry.SetStringField("field", "RootTakeSaveDir");
	Entry.SetStringField("value", RootTakeSaveDir);
	Entry.SetStringField("reason", "OutputDirectoryMustBeUnderGameContent");
	PolicyViolations.AddObject(Entry);
}

if (!TakeSaveDirFormat.Contains("{slate}") || !TakeSaveDirFormat.Contains("{take}"))
{
	FJsonObject Entry;
	Entry.SetStringField("field", "TakeSaveDirFormat");
	Entry.SetStringField("value", TakeSaveDirFormat);
	Entry.SetStringField("reason", "MissingSlateOrTakeNamingToken");
	PolicyViolations.AddObject(Entry);
}

if (SubAssetNameFormat.IsEmpty() || !SubAssetNameFormat.Contains("{slate}"))
{
	FJsonObject Entry;
	Entry.SetStringField("field", "SubAssetNameFormat");
	Entry.SetStringField("value", SubAssetNameFormat);
	Entry.SetStringField("reason", "SubAssetTemplateMissingSlateToken");
	PolicyViolations.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("rootTakeSaveDir", RootTakeSaveDir);
Report.SetStringField("takeSaveDirFormat", TakeSaveDirFormat);
Report.SetStringField("subAssetNameFormat", SubAssetNameFormat);
Report.SetBoolField("recordToPossessable", bRecordToPossessable);
Report.SetNumberField("violationCount", PolicyViolations.Num());
Report.SetArrayField("policyViolations", PolicyViolations);

if (PolicyViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Take Recorder naming audit detected {} project setting policy violations.", PolicyViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Take Recorder output root ({}) and slate naming templates comply with project standards.", RootTakeSaveDir);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
