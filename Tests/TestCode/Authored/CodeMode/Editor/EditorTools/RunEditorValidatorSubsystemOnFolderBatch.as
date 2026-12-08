/**
 * @version v1
 * @summary Runs UEditorValidatorSubsystem batch validation across a target content folder and aggregates pass, warning, and invalid counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * run-editor-validator-subsystem-on-folder-batch
 */
/**
 * @begin run-editor-validator-subsystem-on-folder-batch
 * @summary Invokes UEditorValidatorSubsystem::IsAssetValidWithContext across every asset in /Game/Characters/ and emits structured validation results.
 * @topic CodeMode
 */
UEditorValidatorSubsystem ValidatorSubsystem = UEditorValidatorSubsystem::Get();
if (ValidatorSubsystem == nullptr)
{
	Throw("UEditorValidatorSubsystem is unavailable in the current editor session.");
}

FName TargetFolder = FName("/Game/Characters");
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(TargetFolder, Assets, true);

int32 ValidCount = 0;
int32 InvalidCount = 0;
int32 NotValidatedCount = 0;
int32 TotalWarnings = 0;
int32 TotalErrors = 0;
FJsonArray InvalidAssets;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	FAssetData Asset = Assets[Idx];
	TArray<FText> ValidationErrors;
	TArray<FText> ValidationWarnings;
	EDataValidationResult Result = ValidatorSubsystem.ValidateAssetDataWithDetails(Asset, ValidationErrors, ValidationWarnings);

	TotalErrors += ValidationErrors.Num();
	TotalWarnings += ValidationWarnings.Num();

	if (Result == EDataValidationResult::Valid)
	{
		ValidCount += 1;
	}
	else if (Result == EDataValidationResult::Invalid)
	{
		InvalidCount += 1;
		FJsonArray ErrList;
		for (int32 EIdx = 0; EIdx < ValidationErrors.Num(); ++EIdx)
		{
			ErrList.AddString(FString::Format("{}", ValidationErrors[EIdx]));
		}
		FJsonArray WarnList;
		for (int32 WIdx = 0; WIdx < ValidationWarnings.Num(); ++WIdx)
		{
			WarnList.AddString(FString::Format("{}", ValidationWarnings[WIdx]));
		}

		FJsonObject Fail;
		Fail.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Fail.SetStringField("assetClass", FString::Format("{}", Asset.AssetClassPath.AssetName));
		Fail.SetArrayField("errors", ErrList);
		Fail.SetArrayField("warnings", WarnList);
		InvalidAssets.AddObject(Fail);
	}
	else
	{
		NotValidatedCount += 1;
	}
}

FJsonObject Report;
Report.SetStringField("targetFolder", FString::Format("{}", TargetFolder));
Report.SetNumberField("totalAssets", Assets.Num());
Report.SetNumberField("validCount", ValidCount);
Report.SetNumberField("invalidCount", InvalidCount);
Report.SetNumberField("notValidatedCount", NotValidatedCount);
Report.SetNumberField("totalErrors", TotalErrors);
Report.SetNumberField("totalWarnings", TotalWarnings);
Report.SetArrayField("invalidAssets", InvalidAssets);

if (InvalidCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "UEditorValidatorSubsystem folder batch failed: {} invalid assets ({} errors, {} warnings).", InvalidCount, TotalErrors, TotalWarnings);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "UEditorValidatorSubsystem folder batch passed: {} valid, {} skipped, {} warnings.", ValidCount, NotValidatedCount, TotalWarnings);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
