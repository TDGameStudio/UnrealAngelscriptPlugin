/**
 * @version v1
 * @summary Cross-references active FShaderCompilingManager material jobs with AssetRegistry materials to identify assets driving shader permutation explosions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-mat-shader-complexity-compile-backlog
 */
/**
 * @begin check-mat-shader-complexity-compile-backlog
 * @summary Inspects pending material shader jobs in FShaderCompilingManager and flags master materials with unusually high queued permutation counts.
 * @topic CodeMode
 */
TArray<FQueuedMaterialShaderInfo> QueuedMaterials;
ShaderCompilingManager::GetQueuedMaterialJobs(QueuedMaterials);

FJsonArray HeavyBacklogMaterials;
int32 TotalQueuedShaders = 0;
int32 PermutationAlertThreshold = 64;

for (int32 Index = 0; Index < QueuedMaterials.Num(); ++Index)
{
	FQueuedMaterialShaderInfo Info = QueuedMaterials[Index];
	TotalQueuedShaders += Info.NumPendingShaders;

	if (Info.NumPendingShaders >= PermutationAlertThreshold)
	{
		FJsonObject Item;
		Item.SetStringField("materialPath", Info.MaterialAssetPath);
		Item.SetNumberField("pendingShaders", Info.NumPendingShaders);
		Item.SetStringField("qualityLevel", Info.QualityLevelName);
		Item.SetBoolField("hasStaticSwitchBranches", Info.bHasStaticSwitches);
		HeavyBacklogMaterials.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Material {} queued {} shader permutations.", Info.MaterialAssetPath, Info.NumPendingShaders);
	}
}

FJsonObject Report;
Report.SetNumberField("queuedMaterialCount", QueuedMaterials.Num());
Report.SetNumberField("totalQueuedShaders", TotalQueuedShaders);
Report.SetNumberField("heavyMaterialCount", HeavyBacklogMaterials.Num());
Report.SetArrayField("heavyMaterials", HeavyBacklogMaterials);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} compiling materials totaling {} shaders ({} heavy).", QueuedMaterials.Num(), TotalQueuedShaders, HeavyBacklogMaterials.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
