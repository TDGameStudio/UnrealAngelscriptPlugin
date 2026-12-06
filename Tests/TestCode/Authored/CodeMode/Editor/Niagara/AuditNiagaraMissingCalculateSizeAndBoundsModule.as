/**
 * @version v1
 * @summary Traverses UNiagaraGraph module stacks to detect emitters missing CalculateSizeAndBounds or dynamic bounds updates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * audit-niagara-missing-calculate-size-and-bounds-module
 */
/**
 * @begin audit-niagara-missing-calculate-size-and-bounds-module
 * @summary Walks UNiagaraNodeFunctionCall nodes in emitter update and particle update stages to verify bounds calculation coverage.
 * @topic CodeMode
 */
TArray<FAssetData> NiagaraAssets;
AssetRegistry::GetAssetsByPath(n"/Game/VFX", NiagaraAssets, true);

FJsonArray MissingBoundsModules;
int32 AuditedEmitters = 0;

for (int32 Index = 0; Index < NiagaraAssets.Num(); ++Index)
{
	UNiagaraSystem System = Cast<UNiagaraSystem>(NiagaraAssets[Index].GetAsset());
	if (System == nullptr || System.bFixedBounds)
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

		AuditedEmitters += 1;
		TArray<FNiagaraModuleStackEntry> Modules = NiagaraAudit::GetEmitterModuleStack(Handles[EmitterIdx]);
		bool bHasBoundsModule = false;
		bool bUsesDynamicBounds = NiagaraAudit::IsUsingDynamicBounds(Handles[EmitterIdx]);

		for (int32 ModIdx = 0; ModIdx < Modules.Num(); ++ModIdx)
		{
			if (!Modules[ModIdx].bIsEnabled)
			{
				continue;
			}

			FString ModuleName = Modules[ModIdx].FunctionDisplayName;
			if (ModuleName.Contains("CalculateSizeAndBounds") || ModuleName.Contains("UpdateBounds") || ModuleName.Contains("SetBounds"))
			{
				bHasBoundsModule = true;
				break;
			}
		}

		if (bUsesDynamicBounds && !bHasBoundsModule)
		{
			FJsonObject Entry;
			Entry.SetStringField("systemPath", System.GetPathName());
			Entry.SetStringField("emitterName", Handles[EmitterIdx].GetName().ToString());
			Entry.SetNumberField("moduleCount", Modules.Num());
			MissingBoundsModules.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedDynamicBoundsEmitters", AuditedEmitters);
Report.SetNumberField("missingModuleCount", MissingBoundsModules.Num());
Report.SetArrayField("missingBoundsModules", MissingBoundsModules);

Log(f"Audited {AuditedEmitters} dynamic-bounds emitters; {MissingBoundsModules.Num()} lack a CalculateSizeAndBounds module.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
