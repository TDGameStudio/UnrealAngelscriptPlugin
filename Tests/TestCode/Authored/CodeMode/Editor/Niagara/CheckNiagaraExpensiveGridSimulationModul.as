/**
 * @version v1
 * @summary Walks UNiagaraGraph module stacks to flag emitters using expensive Grid2D, Grid3D, or NeighborGrid3D simulation stages without scalability gating.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-expensive-grid-simulation-modul
 */
/**
 * @begin check-niagara-expensive-grid-simulation-modul
 * @summary Detects Niagara emitters invoking fluid or neighbor grid data interfaces and reports grid resolution and scalability status.
 * @topic CodeMode
 */
TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray GridUsages;
int32 AuditedSystems = 0;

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

		TArray<FNiagaraModuleStackEntry> Modules = NiagaraAudit::GetEmitterModuleStack(Handles[EmitterIdx]);
		TArray<FString> MatchedGridModules;
		for (int32 ModIdx = 0; ModIdx < Modules.Num(); ++ModIdx)
		{
			if (!Modules[ModIdx].bIsEnabled)
			{
				continue;
			}

			FString ScriptPath = Modules[ModIdx].ScriptAssetPath;
			if (ScriptPath.Contains("Grid2D") || ScriptPath.Contains("Grid3D") || ScriptPath.Contains("NeighborGrid"))
			{
				MatchedGridModules.Add(Modules[ModIdx].FunctionDisplayName);
			}
		}

		if (MatchedGridModules.Num() > 0)
		{
			bool bHasQualityGating = NiagaraAudit::HasPlatformQualityGating(Handles[EmitterIdx]);
			FJsonArray ModNames;
			for (int32 NameIdx = 0; NameIdx < MatchedGridModules.Num(); ++NameIdx)
			{
				ModNames.AddString(MatchedGridModules[NameIdx]);
			}

			FJsonObject Entry;
			Entry.SetStringField("systemPath", System.GetPathName());
			Entry.SetStringField("emitterName", Handles[EmitterIdx].GetName().ToString());
			Entry.SetBoolField("hasQualityGating", bHasQualityGating);
			Entry.SetArrayField("gridModules", ModNames);
			GridUsages.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSystems", AuditedSystems);
Report.SetNumberField("gridEmitterCount", GridUsages.Num());
Report.SetArrayField("gridEmitters", GridUsages);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Niagara systems; found {} emitters using Grid2D, Grid3D, or NeighborGrid modules.", AuditedSystems, GridUsages.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
