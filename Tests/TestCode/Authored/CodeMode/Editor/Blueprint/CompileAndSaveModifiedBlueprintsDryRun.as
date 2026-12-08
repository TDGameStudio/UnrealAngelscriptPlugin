/**
 * @version v1
 * @summary Performs a dry-run compile and source-control readiness check for dirty Blueprints before batch saving.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:EditorWorkflow
 *
 * compile-and-save-modified-blueprints-dry-run
 */
/**
 * @begin compile-and-save-modified-blueprints-dry-run
 * @summary Inspects source control lock state and compile results for Blueprints under /Game/Gameplay without writing files to disk.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), Assets, true);

FJsonArray ReadyToSave;
FJsonArray BlockedBySourceControl;
FJsonArray BlockedByCompileErrors;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	FBlueprintCompileReport CompileReport = BlueprintAudit::CompileWithReport(BP);
	FString PackagePath = Asset.PackageName.ToString();

	if (CompileReport.ErrorCount > 0)
	{
		FJsonObject Err;
		Err.SetStringField("packagePath", PackagePath);
		Err.SetNumberField("errorCount", CompileReport.ErrorCount);
		BlockedByCompileErrors.AddObject(Err);
		continue;
	}

	FSourceControlFileState SCCState = SourceControl::GetFileState(PackagePath);
	if (SCCState.bIsCheckedOutOther)
	{
		FJsonObject Locked;
		Locked.SetStringField("packagePath", PackagePath);
		Locked.SetStringField("checkedOutBy", SCCState.OtherUserName);
		BlockedBySourceControl.AddObject(Locked);
	}
	else if (SCCState.bCanCheckout || SCCState.bIsCheckedOut)
	{
		FJsonObject Ready;
		Ready.SetStringField("packagePath", PackagePath);
		Ready.SetBoolField("alreadyCheckedOut", SCCState.bIsCheckedOut);
		ReadyToSave.AddObject(Ready);
	}
}

FJsonObject Report;
Report.SetBoolField("dryRun", true);
Report.SetNumberField("readyToSaveCount", ReadyToSave.Num());
Report.SetNumberField("blockedBySourceControlCount", BlockedBySourceControl.Num());
Report.SetNumberField("blockedByCompileErrorCount", BlockedByCompileErrors.Num());
Report.SetArrayField("readyToSave", ReadyToSave);
Report.SetArrayField("blockedBySourceControl", BlockedBySourceControl);
Report.SetArrayField("blockedByCompileErrors", BlockedByCompileErrors);

UE_LOGFMT(LogAngelscript, Log, "Dry-run compile/save audit: {} ready, {} locked by SCC, {} compile errors.", ReadyToSave.Num(), BlockedBySourceControl.Num(), BlockedByCompileErrors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
