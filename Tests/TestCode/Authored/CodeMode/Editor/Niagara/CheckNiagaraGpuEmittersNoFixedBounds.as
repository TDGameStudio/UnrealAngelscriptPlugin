/**
 * @version v1
 * @summary Audits Niagara systems for GPU-simulated emitters missing fixed bounds or using degenerate zero-volume bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-gpu-emitters-no-fixed-bounds
 */
/**
 * @begin check-niagara-gpu-emitters-no-fixed-bounds
 * @summary Scans UNiagaraSystem assets under /Game/VFX and flags GPUComputeSim emitters lacking valid fixed bounding boxes.
 * @topic CodeMode
 */
TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray Violations;
int32 AuditedSystems = 0;
int32 AuditedGpuEmitters = 0;

for (int32 Index = 0; Index < NiagaraAssets.Num(); ++Index)
{
	UNiagaraSystem System = Cast<UNiagaraSystem>(NiagaraAssets[Index].GetAsset());
	if (System == nullptr)
	{
		continue;
	}

	AuditedSystems += 1;
	TArray<FNiagaraEmitterHandle> Handles = System.GetEmitterHandles();
	for (int32 EmitterIdx = 0; EmitterIdx < Handles.Num(); ++EmitterIdx)
	{
		if (!Handles[EmitterIdx].GetIsEnabled())
		{
			continue;
		}

		FVersionedNiagaraEmitterData EmitterData = NiagaraAudit::GetEmitterData(Handles[EmitterIdx]);
		if (EmitterData.SimTarget != ENiagaraSimTarget::GPUComputeSim)
		{
			continue;
		}

		AuditedGpuEmitters += 1;
		bool bHasFixedBounds = System.bFixedBounds || EmitterData.CalculateBoundsMode == ENiagaraEmitterCalculateBoundMode::Fixed;
		FBox FixedBounds = EmitterData.FixedBounds;
		FVector BoundsSize = FixedBounds.GetSize();
		bool bDegenerateBounds = BoundsSize.X <= 1.0f || BoundsSize.Y <= 1.0f || BoundsSize.Z <= 1.0f;

		if (!bHasFixedBounds || bDegenerateBounds)
		{
			FJsonObject Entry;
			Entry.SetStringField("systemPath", System.GetPathName());
			Entry.SetStringField("emitterName", Handles[EmitterIdx].GetName().ToString());
			Entry.SetBoolField("hasFixedBounds", bHasFixedBounds);
			Entry.SetBoolField("degenerateVolume", bDegenerateBounds);
			Entry.SetNumberField("boundsVolume", BoundsSize.X * BoundsSize.Y * BoundsSize.Z);
			Violations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSystems", AuditedSystems);
Report.SetNumberField("auditedGpuEmitters", AuditedGpuEmitters);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} GPU emitters across {} Niagara systems; found {} missing or degenerate fixed bounds.", AuditedGpuEmitters, AuditedSystems, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
