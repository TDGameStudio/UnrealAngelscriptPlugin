/**
 * @version v1
 * @summary Inspects Niagara system scalability overrides and effect type culling settings to find VFX that never cull by distance or visibility.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-scale-overrides-and-culling
 */
/**
 * @begin check-niagara-scale-overrides-and-culling
 * @summary Audits FNiagaraSystemScalabilityOverrides and effective cull distances on Niagara systems to catch uncapped background effects.
 * @topic CodeMode
 */
float32 MaxAllowedCullDistance = 15000.0f;
TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray UnculledSystems;
int32 AuditedSystems = 0;

for (int32 Index = 0; Index < NiagaraAssets.Num(); ++Index)
{
	UNiagaraSystem System = Cast<UNiagaraSystem>(NiagaraAssets[Index].GetAsset());
	if (System == nullptr)
	{
		continue;
	}

	AuditedSystems += 1;
	FNiagaraEffectiveScalability Effective = NiagaraAudit::ResolveEffectiveScalability(System);
	bool bMissingDistanceCull = !Effective.bCullByDistance || Effective.MaxDistance > MaxAllowedCullDistance;
	bool bMissingVisibilityCull = !Effective.bCullByMaxTimeWithoutRender;
	bool bHasLocalOverrides = Effective.OverrideCount > 0;

	if (bMissingDistanceCull || bMissingVisibilityCull)
	{
		FJsonObject Entry;
		Entry.SetStringField("systemPath", System.GetPathName());
		Entry.SetBoolField("cullByDistance", Effective.bCullByDistance);
		Entry.SetNumberField("maxDistance", Effective.MaxDistance);
		Entry.SetBoolField("cullByVisibility", Effective.bCullByMaxTimeWithoutRender);
		Entry.SetNumberField("maxTimeWithoutRender", Effective.MaxTimeWithoutRender);
		Entry.SetBoolField("hasScalabilityOverrides", bHasLocalOverrides);
		UnculledSystems.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSystems", AuditedSystems);
Report.SetNumberField("maxAllowedCullDistance", MaxAllowedCullDistance);
Report.SetNumberField("unculledCount", UnculledSystems.Num());
Report.SetArrayField("unculledSystems", UnculledSystems);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Niagara systems for scalability culling; {} lack distance or off-screen culling.", AuditedSystems, UnculledSystems.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
