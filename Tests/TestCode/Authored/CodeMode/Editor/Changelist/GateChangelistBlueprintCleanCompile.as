/**
 * @version v1
 * @summary Incrementally compiles only modified Blueprint assets in the active changelist and gates submission on compile errors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * gate-changelist-blueprint-clean-compile
 */
/**
 * @begin gate-changelist-blueprint-clean-compile
 * @summary Loads Blueprints touched by the active changelist, compiles each with FKismetEditorUtilities, and records error or warning diagnostics.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int32 CompiledBlueprints = 0;
int32 CleanBlueprints = 0;
int32 WarningBlueprints = 0;
FJsonArray FailedBlueprints;
FJsonArray WarningList;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString PackageName;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], PackageName))
	{
		continue;
	}

	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPackageName(FName(PackageName), Assets);
	for (int32 AssetIdx = 0; AssetIdx < Assets.Num(); ++AssetIdx)
	{
		FString ClassName = FString::Format("{}", Assets[AssetIdx].AssetClassPath.AssetName);
		if (ClassName != "Blueprint" && ClassName != "WidgetBlueprint" && ClassName != "AnimBlueprint")
		{
			continue;
		}

		UBlueprint LoadedBP = Cast<UBlueprint>(Assets[AssetIdx].GetAsset());
		if (LoadedBP == nullptr)
		{
			FJsonObject LoadErr;
			LoadErr.SetStringField("packageName", PackageName);
			LoadErr.SetStringField("reason", "FailedToLoadBlueprint");
			FailedBlueprints.AddObject(LoadErr);
			continue;
		}

		CompiledBlueprints += 1;
		FBlueprintCompileReport CompileResult = BlueprintAudit::CompileWithReport(LoadedBP);

		if (CompileResult.ErrorCount > 0 || CompileResult.Status == EBlueprintStatus::BS_Error)
		{
			FJsonObject FailEntry;
			FailEntry.SetStringField("packageName", PackageName);
			FailEntry.SetStringField("blueprintClass", ClassName);
			FailEntry.SetNumberField("errorCount", CompileResult.ErrorCount);
			FailEntry.SetNumberField("warningCount", CompileResult.WarningCount);
			FailEntry.SetStringField("firstErrorMessage", CompileResult.FirstErrorMessage);
			FailedBlueprints.AddObject(FailEntry);
		}
		else if (CompileResult.WarningCount > 0)
		{
			WarningBlueprints += 1;
			FJsonObject WarnEntry;
			WarnEntry.SetStringField("packageName", PackageName);
			WarnEntry.SetNumberField("warningCount", CompileResult.WarningCount);
			WarnEntry.SetStringField("firstWarningMessage", CompileResult.FirstWarningMessage);
			WarningList.AddObject(WarnEntry);
		}
		else
		{
			CleanBlueprints += 1;
		}
	}
}

bool bGatePassed = FailedBlueprints.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("compiledBlueprints", CompiledBlueprints);
Report.SetNumberField("cleanBlueprints", CleanBlueprints);
Report.SetNumberField("warningBlueprints", WarningBlueprints);
Report.SetNumberField("failedBlueprintsCount", FailedBlueprints.Num());
Report.SetArrayField("failures", FailedBlueprints);
Report.SetArrayField("warnings", WarningList);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Changelist Blueprint compile gate failed: {} of {} Blueprints had compile errors.", FailedBlueprints.Num(), CompiledBlueprints);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Changelist Blueprint compile gate passed: {} clean, {} with warnings.", CleanBlueprints, WarningBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
