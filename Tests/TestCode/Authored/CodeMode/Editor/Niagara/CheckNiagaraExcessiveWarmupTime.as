/**
 * @version v1
 * @summary Flags Niagara systems with excessive WarmupTime or WarmupTickCount that cause frame hitches when spawned at runtime.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-excessive-warmup-time
 */
/**
 * @begin check-niagara-excessive-warmup-time
 * @summary Scans UNiagaraSystem warmup settings and reports systems exceeding 2.0 seconds of warmup or 30 warmup simulation ticks.
 * @topic CodeMode
 */
float32 MaxWarmupSeconds = 2.0f;
int32 MaxWarmupTicks = 30;

TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray HeavyWarmupSystems;
int32 AuditedSystems = 0;

for (int32 Index = 0; Index < NiagaraAssets.Num(); ++Index)
{
	UNiagaraSystem System = Cast<UNiagaraSystem>(NiagaraAssets[Index].GetAsset());
	if (System == nullptr)
	{
		continue;
	}

	AuditedSystems += 1;
	float32 WarmupTime = System.GetWarmupTime();
	int32 WarmupTickCount = System.GetWarmupTickCount();
	float32 WarmupTickDelta = System.GetWarmupTickDelta();

	if (WarmupTime > MaxWarmupSeconds || WarmupTickCount > MaxWarmupTicks)
	{
		FJsonObject Entry;
		Entry.SetStringField("systemPath", System.GetPathName());
		Entry.SetNumberField("warmupTimeSeconds", WarmupTime);
		Entry.SetNumberField("warmupTickCount", WarmupTickCount);
		Entry.SetNumberField("warmupTickDelta", WarmupTickDelta);
		Entry.SetNumberField("emitterCount", System.GetEmitterHandles().Num());
		HeavyWarmupSystems.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSystems", AuditedSystems);
Report.SetNumberField("maxWarmupSeconds", MaxWarmupSeconds);
Report.SetNumberField("maxWarmupTicks", MaxWarmupTicks);
Report.SetNumberField("heavyWarmupCount", HeavyWarmupSystems.Num());
Report.SetArrayField("heavyWarmupSystems", HeavyWarmupSystems);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Niagara systems; {} exceed warmup time or tick count thresholds.", AuditedSystems, HeavyWarmupSystems.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
