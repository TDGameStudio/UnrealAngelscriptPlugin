/**
 * @version v1
 * @summary Reads compiled UNiagaraScript VM bytecode instruction counts and GPU compute shader register counts against VFX budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-vm-gpu-shader-instruction-budget
 */
/**
 * @begin check-niagara-vm-gpu-shader-instruction-budget
 * @summary Evaluates compiled Niagara emitter scripts for excessive VM opcodes or GPU compute instruction counts.
 * @topic CodeMode
 */
int32 MaxVmInstructions = 450;
int32 MaxGpuInstructions = 350;

TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray OverBudgetScripts;
int32 AuditedScripts = 0;

for (int32 Index = 0; Index < NiagaraAssets.Num(); ++Index)
{
	UNiagaraSystem System = Cast<UNiagaraSystem>(NiagaraAssets[Index].GetAsset());
	if (System == nullptr)
	{
		continue;
	}

	TArray<FNiagaraCompiledScriptStats> ScriptStats = NiagaraAudit::GetCompiledScriptStats(System);
	for (int32 StatIdx = 0; StatIdx < ScriptStats.Num(); ++StatIdx)
	{
		AuditedScripts += 1;
		bool bExceedsVm = ScriptStats[StatIdx].VmInstructionCount > MaxVmInstructions;
		bool bExceedsGpu = ScriptStats[StatIdx].GpuInstructionCount > MaxGpuInstructions;

		if (bExceedsVm || bExceedsGpu)
		{
			FJsonObject Entry;
			Entry.SetStringField("systemPath", System.GetPathName());
			Entry.SetStringField("emitterName", ScriptStats[StatIdx].EmitterName);
			Entry.SetStringField("usageStage", ScriptStats[StatIdx].UsageStageName);
			Entry.SetNumberField("vmInstructions", ScriptStats[StatIdx].VmInstructionCount);
			Entry.SetNumberField("gpuInstructions", ScriptStats[StatIdx].GpuInstructionCount);
			Entry.SetNumberField("tempRegisterCount", ScriptStats[StatIdx].TempRegisterCount);
			OverBudgetScripts.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedScripts", AuditedScripts);
Report.SetNumberField("maxVmInstructions", MaxVmInstructions);
Report.SetNumberField("maxGpuInstructions", MaxGpuInstructions);
Report.SetNumberField("overBudgetCount", OverBudgetScripts.Num());
Report.SetArrayField("overBudgetScripts", OverBudgetScripts);

UE_LOGFMT(LogAngelscript, Log, "Audited {} compiled Niagara scripts; {} exceed VM or GPU instruction budgets.", AuditedScripts, OverBudgetScripts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
