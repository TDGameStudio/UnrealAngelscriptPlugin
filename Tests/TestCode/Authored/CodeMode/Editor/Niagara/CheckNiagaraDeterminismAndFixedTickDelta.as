/**
 * @version v1
 * @summary Audits gameplay-critical Niagara combat systems for determinism flags and fixed tick delta consistency across emitters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-determinism-and-fixed-tick-delta
 */
/**
 * @begin check-niagara-determinism-and-fixed-tick-delta
 * @summary Verifies that combat VFX systems under /Game/VFX/Combat enforce deterministic RNG and consistent fixed tick deltas.
 * @topic CodeMode
 */
TArray<FAssetData> CombatVfxAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX/Combat"), CombatVfxAssets, true);

FJsonArray NonDeterministicSystems;
int32 AuditedSystems = 0;

for (int32 Index = 0; Index < CombatVfxAssets.Num(); ++Index)
{
	UNiagaraSystem System = Cast<UNiagaraSystem>(CombatVfxAssets[Index].GetAsset());
	if (System == nullptr)
	{
		continue;
	}

	AuditedSystems += 1;
	bool bHasFixedTick = System.bFixedTickDelta;
	TArray<FNiagaraEmitterHandle> Handles = System.GetEmitterHandles();
	int32 NonDeterministicEmitterCount = 0;

	for (int32 EmitterIdx = 0; EmitterIdx < Handles.Num(); ++EmitterIdx)
	{
		if (!Handles[EmitterIdx].GetIsEnabled())
		{
			continue;
		}

		FVersionedNiagaraEmitterData EmitterData = NiagaraAudit::GetEmitterData(Handles[EmitterIdx]);
		if (!EmitterData.bDeterminism)
		{
			NonDeterministicEmitterCount += 1;
		}
	}

	if (!bHasFixedTick || NonDeterministicEmitterCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("systemPath", System.GetPathName());
		Entry.SetBoolField("fixedTickDelta", bHasFixedTick);
		Entry.SetNumberField("fixedTickDeltaTime", System.FixedTickDeltaTime);
		Entry.SetNumberField("nonDeterministicEmitters", NonDeterministicEmitterCount);
		NonDeterministicSystems.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedCombatSystems", AuditedSystems);
Report.SetNumberField("nonDeterministicCount", NonDeterministicSystems.Num());
Report.SetArrayField("nonDeterministicSystems", NonDeterministicSystems);

UE_LOGFMT(LogAngelscript, Log, "Audited {} combat Niagara systems; {} lack fixed tick delta or full emitter determinism.", AuditedSystems, NonDeterministicSystems.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
