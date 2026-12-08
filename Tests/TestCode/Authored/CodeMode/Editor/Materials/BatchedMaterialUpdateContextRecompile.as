/**
 * @version v1
 * @summary Batches bulk material instance static switch and parent updates inside a single FMaterialUpdateContext scope to avoid per-asset shader stalls.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * batched-material-update-context-recompile
 */
/**
 * @begin batched-material-update-context-recompile
 * @summary Opens a single FMaterialUpdateContext via Clang C++ bindings, updates static switches across foliage instances, and triggers one unified recompile.
 * @topic CodeMode
 */
FName FoliageMaterialFolder = FName("/Game/Foliage/Materials");
FName WindSwitchName = FName("bEnablePivotPainterWind");

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FoliageMaterialFolder, Assets, true);

FJsonArray UpdatedPaths;
int32 BatchedCount = 0;

{
	FMaterialUpdateContext UpdateContext;

	for (int32 Index = 0; Index < Assets.Num(); ++Index)
	{
		UMaterialInstanceConstant Instance = Cast<UMaterialInstanceConstant>(Assets[Index].GetAsset());
		if (Instance == nullptr)
		{
			continue;
		}

		bool bWindEnabled = UMaterialEditingLibrary::GetMaterialInstanceStaticSwitchParameterValue(Instance, WindSwitchName);
		if (bWindEnabled)
		{
			continue;
		}

		Instance.Modify();
		UpdateContext.AddMaterialInstance(Instance);
		UMaterialEditingLibrary::SetMaterialInstanceStaticSwitchParameterValue(Instance, WindSwitchName, true);
		Instance.PostEditChange();

		BatchedCount += 1;
		UpdatedPaths.AddString(Instance.GetPathName());
	}
}

FJsonObject Report;
Report.SetStringField("folder", FString::Format("{}", FoliageMaterialFolder));
Report.SetStringField("switchParameter", FString::Format("{}", WindSwitchName));
Report.SetNumberField("batchedMaterialInstances", BatchedCount);
Report.SetBoolField("singleScopeRecompile", true);
Report.SetArrayField("updatedInstances", UpdatedPaths);

UE_LOGFMT(LogAngelscript, Log, "Batched {} foliage material instance updates inside one FMaterialUpdateContext scope.", BatchedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
