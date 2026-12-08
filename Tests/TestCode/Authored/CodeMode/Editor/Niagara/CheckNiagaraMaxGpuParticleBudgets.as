/**
 * @version v1
 * @summary Audits Niagara GPU emitters whose fixed particle allocation count or per-frame spawn budget exceeds platform VRAM limits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-max-gpu-particle-budgets
 */
/**
 * @begin check-niagara-max-gpu-particle-budgets
 * @summary Evaluates GPU particle pool allocations and per-frame spawn caps across Niagara emitters against memory ceilings.
 * @topic CodeMode
 */
int32 MaxGpuAllocationBudget = 100000;
int32 MaxGpuSpawnPerFrameBudget = 20000;

TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray OverBudgetEmitters;
int32 TotalGpuEmitters = 0;
int64 TotalAllocatedParticles = 0;

for (int32 Index = 0; Index < NiagaraAssets.Num(); ++Index)
{
	UNiagaraSystem System = Cast<UNiagaraSystem>(NiagaraAssets[Index].GetAsset());
	if (System == nullptr)
	{
		continue;
	}

	TArray<FNiagaraEmitterHandle> Handles = System.GetEmitterHandles();
	for (int32 EmitterIdx = 0; EmitterIdx < Handles.Num(); ++EmitterIdx)
	{
		if (!Handles[EmitterIdx].GetIsEnabled())
		{
			continue;
		}

		FNiagaraGpuBudgetStats Stats = NiagaraAudit::GetGpuEmitterBudgetStats(Handles[EmitterIdx]);
		if (!Stats.bIsGpuSim)
		{
			continue;
		}

		TotalGpuEmitters += 1;
		TotalAllocatedParticles += Stats.AllocationCount;

		if (Stats.AllocationCount > MaxGpuAllocationBudget || Stats.MaxSpawnPerFrame > MaxGpuSpawnPerFrameBudget)
		{
			FJsonObject Entry;
			Entry.SetStringField("systemPath", System.GetPathName());
			Entry.SetStringField("emitterName", Handles[EmitterIdx].GetName().ToString());
			Entry.SetStringField("allocationMode", Stats.AllocationModeName);
			Entry.SetNumberField("allocationCount", Stats.AllocationCount);
			Entry.SetNumberField("maxSpawnPerFrame", Stats.MaxSpawnPerFrame);
			Entry.SetNumberField("estimatedBufferBytes", Stats.EstimatedParticleBufferBytes);
			OverBudgetEmitters.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalGpuEmitters", TotalGpuEmitters);
Report.SetNumberField("totalAllocatedParticles", TotalAllocatedParticles);
Report.SetNumberField("maxGpuAllocationBudget", MaxGpuAllocationBudget);
Report.SetNumberField("overBudgetCount", OverBudgetEmitters.Num());
Report.SetArrayField("overBudgetEmitters", OverBudgetEmitters);

UE_LOGFMT(LogAngelscript, Log, "Audited {} GPU emitters; {} exceed GPU particle allocation or per-frame spawn budgets.", TotalGpuEmitters, OverBudgetEmitters.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
