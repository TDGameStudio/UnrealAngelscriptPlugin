/**
 * @version v1
 * @summary Batch-replaces a deprecated UNiagaraScript reference on UNiagaraNodeFunctionCall nodes across Niagara systems and marks modified graphs dirty.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * replace-deprecated-niagara-module-in-graph
 */
/**
 * @begin replace-deprecated-niagara-module-in-graph
 * @summary Swaps legacy AddVelocityFromPoint module references to the replacement script across /Game/VFX and requests recompilation.
 * @topic CodeMode
 */
FString DeprecatedScriptPath = "/Niagara/Modules/Velocity/AddVelocityFromPoint.AddVelocityFromPoint";
FString ReplacementScriptPath = "/Niagara/Modules/Velocity/AddVelocity.AddVelocity";

UNiagaraScript ReplacementScript = Cast<UNiagaraScript>(LoadObject(nullptr, ReplacementScriptPath));
if (ReplacementScript == nullptr)
{
	Throw(FString::Format("Replacement Niagara script could not be loaded: {}", ReplacementScriptPath));
}

TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray UpdatedSystems;
int32 TotalReplacedNodes = 0;

for (int32 Index = 0; Index < NiagaraAssets.Num(); ++Index)
{
	UNiagaraSystem System = Cast<UNiagaraSystem>(NiagaraAssets[Index].GetAsset());
	if (System == nullptr)
	{
		continue;
	}

	int32 ReplacedInSystem = NiagaraAudit::ReplaceModuleScriptInSystem(System, DeprecatedScriptPath, ReplacementScript);
	if (ReplacedInSystem > 0)
	{
		System.Modify();
		System.RequestCompile(false);
		TotalReplacedNodes += ReplacedInSystem;

		FJsonObject Entry;
		Entry.SetStringField("systemPath", System.GetPathName());
		Entry.SetNumberField("replacedNodeCount", ReplacedInSystem);
		UpdatedSystems.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("deprecatedScript", DeprecatedScriptPath);
Report.SetStringField("replacementScript", ReplacementScriptPath);
Report.SetNumberField("updatedSystemCount", UpdatedSystems.Num());
Report.SetNumberField("totalReplacedNodes", TotalReplacedNodes);
Report.SetArrayField("updatedSystems", UpdatedSystems);

UE_LOGFMT(LogAngelscript, Log, "Replaced {} deprecated Niagara module nodes across {} systems.", TotalReplacedNodes, UpdatedSystems.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
