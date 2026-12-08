/**
 * @version v1
 * @summary Inspects Niagara emitter renderers for expensive dynamic light renderers and high-tessellation ribbon renderers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-ribbon-light-renderer-overuse
 */
/**
 * @begin check-niagara-ribbon-light-renderer-overuse
 * @summary Flags UNiagaraLightRendererProperties emitting dynamic lights and UNiagaraRibbonRendererProperties exceeding tessellation factor limits.
 * @topic CodeMode
 */
int32 MaxRibbonTessellationFactor = 8;

TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray ExpensiveRenderers;
int32 LightRendererCount = 0;
int32 HighTessRibbonCount = 0;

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

		TArray<UNiagaraRendererProperties> Renderers = NiagaraAudit::GetEmitterRenderers(Handles[EmitterIdx]);
		for (int32 RenIdx = 0; RenIdx < Renderers.Num(); ++RenIdx)
		{
			if (Renderers[RenIdx] == nullptr || !Renderers[RenIdx].GetIsEnabled())
			{
				continue;
			}

			UNiagaraLightRendererProperties LightRen = Cast<UNiagaraLightRendererProperties>(Renderers[RenIdx]);
			if (LightRen != nullptr)
			{
				LightRendererCount += 1;
				FJsonObject Entry;
				Entry.SetStringField("systemPath", System.GetPathName());
				Entry.SetStringField("emitterName", Handles[EmitterIdx].GetName().ToString());
				Entry.SetStringField("rendererType", "LightRenderer");
				Entry.SetBoolField("affectsTranslucency", LightRen.bAffectsTranslucency);
				Entry.SetNumberField("radiusScale", LightRen.RadiusScale);
				ExpensiveRenderers.AddObject(Entry);
				continue;
			}

			UNiagaraRibbonRendererProperties RibbonRen = Cast<UNiagaraRibbonRendererProperties>(Renderers[RenIdx]);
			if (RibbonRen != nullptr && RibbonRen.TessellationFactor > MaxRibbonTessellationFactor)
			{
				HighTessRibbonCount += 1;
				FJsonObject Entry;
				Entry.SetStringField("systemPath", System.GetPathName());
				Entry.SetStringField("emitterName", Handles[EmitterIdx].GetName().ToString());
				Entry.SetStringField("rendererType", "RibbonRenderer");
				Entry.SetNumberField("tessellationFactor", RibbonRen.TessellationFactor);
				Entry.SetNumberField("shapeSegments", RibbonRen.MultiPlaneCount);
				ExpensiveRenderers.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("lightRendererCount", LightRendererCount);
Report.SetNumberField("highTessellationRibbonCount", HighTessRibbonCount);
Report.SetNumberField("totalFlaggedRenderers", ExpensiveRenderers.Num());
Report.SetArrayField("flaggedRenderers", ExpensiveRenderers);

UE_LOGFMT(LogAngelscript, Log, "Found {} active Niagara light renderers and {} high-tessellation ribbon renderers.", LightRendererCount, HighTessRibbonCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
