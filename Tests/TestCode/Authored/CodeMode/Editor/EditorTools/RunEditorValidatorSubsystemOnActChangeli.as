/**
 * @version v1
 * @summary Feeds only modified and added packages from the active changelist into UEditorValidatorSubsystem for fast pre-submit validation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * run-editor-validator-subsystem-on-active-changelist
 */
/**
 * @begin run-editor-validator-subsystem-on-active-changelist
 * @summary Resolves active changelist files to FAssetData entries and executes UEditorValidatorSubsystem::ValidateAssetsWithSettings with Changlist usecase.
 * @topic CodeMode
 */
UEditorValidatorSubsystem ValidatorSubsystem = UEditorValidatorSubsystem::Get();
if (ValidatorSubsystem == nullptr)
{
	Throw("UEditorValidatorSubsystem is not initialized.");
}

TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

TArray<FAssetData> AssetsToValidate;
for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString LongPkg;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], LongPkg))
	{
		continue;
	}
	TArray<FAssetData> PkgAssets;
	IAssetRegistry::GetAssetsByPackageName(FName(LongPkg), PkgAssets);
	AssetsToValidate.Append(PkgAssets);
}

FValidateAssetsSettings Settings;
Settings.bSkipExcludedDirectories = true;
Settings.bShowIfNoFailures = false;
Settings.ValidationUsecase = EDataValidationUsecase::PreSubmit;

FValidateAssetsResults Results;
int32 NumChecked = ValidatorSubsystem.ValidateAssetsWithSettings(AssetsToValidate, Settings, Results);

bool bPassed = Results.NumInvalid == 0 && Results.NumUnableToValidate == 0;
FJsonObject Report;
Report.SetBoolField("preSubmitPassed", bPassed);
Report.SetNumberField("changelistFiles", ChangelistFiles.Num());
Report.SetNumberField("assetsSubmittedToValidator", AssetsToValidate.Num());
Report.SetNumberField("numChecked", NumChecked);
Report.SetNumberField("numValid", Results.NumValid);
Report.SetNumberField("numInvalid", Results.NumInvalid);
Report.SetNumberField("numSkipped", Results.NumSkipped);
Report.SetNumberField("numWarnings", Results.NumWarnings);
Report.SetNumberField("numUnableToValidate", Results.NumUnableToValidate);

if (!bPassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Changelist DataValidation failed: {} invalid, {} unable to validate, {} warnings.", Results.NumInvalid, Results.NumUnableToValidate, Results.NumWarnings);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Changelist DataValidation passed: {} valid, {} skipped, {} warnings.", Results.NumValid, Results.NumSkipped, Results.NumWarnings);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
