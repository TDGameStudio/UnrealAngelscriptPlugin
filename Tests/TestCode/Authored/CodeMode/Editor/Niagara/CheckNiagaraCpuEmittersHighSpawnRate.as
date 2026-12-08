/**
 * @version v1
 * @summary Identifies CPU-simulated Niagara emitters with high constant or burst spawn rates that are candidates for GPU simulation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-cpu-emitters-high-spawn-rate
 */
/**
 * @begin check-niagara-cpu-emitters-high-spawn-rate
 * @summary Audits CPUSim Niagara emitter spawn modules for spawn rates above 500 particles per second or bursts above 1000 particles.
 * @topic CodeMode
 */
float32 MaxCpuSpawnRatePerSec = 500.0f;
int32 MaxCpuBurstCount = 1000;

TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray CpuCandidates;
int32 AuditedCpuEmitters = 0;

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

		FNiagaraSpawnProfile SpawnProfile = NiagaraAudit::AnalyzeEmitterSpawnModules(Handles[EmitterIdx]);
		if (SpawnProfile.SimTarget != ENiagaraSimTarget::CPUSim)
		{
			continue;
		}

		AuditedCpuEmitters += 1;
		if (SpawnProfile.MaxSpawnRate > MaxCpuSpawnRatePerSec || SpawnProfile.MaxBurstCount > MaxCpuBurstCount)
		{
			FJsonObject Entry;
			Entry.SetStringField("systemPath", System.GetPathName());
			Entry.SetStringField("emitterName", Handles[EmitterIdx].GetName().ToString());
			Entry.SetNumberField("maxSpawnRate", SpawnProfile.MaxSpawnRate);
			Entry.SetNumberField("maxBurstCount", SpawnProfile.MaxBurstCount);
			Entry.SetBoolField("hasGpuIncompatibleModules", SpawnProfile.bHasGpuIncompatibleModules);
			CpuCandidates.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedCpuEmitters", AuditedCpuEmitters);
Report.SetNumberField("highSpawnCpuCount", CpuCandidates.Num());
Report.SetArrayField("highSpawnCpuEmitters", CpuCandidates);

UE_LOGFMT(LogAngelscript, Log, "Audited {} CPU Niagara emitters; {} exceed CPU spawn rate or burst budgets.", AuditedCpuEmitters, CpuCandidates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
