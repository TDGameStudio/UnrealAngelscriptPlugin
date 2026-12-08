/**
 * @version v1
 * @summary Inspects UNiagaraNodeFunctionCall stacks for expensive raytrace, distance-field, or depth-buffer collision modules on ambient VFX.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-scene-depth-raytrace-coll-module
 */
/**
 * @begin check-niagara-scene-depth-raytrace-coll-module
 * @summary Scans Niagara emitters for active Collision modules and classifies whether they use CPU raycasts, GPU depth buffer, or distance fields.
 * @topic CodeMode
 */
TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX/Ambient"), NiagaraAssets, true);

FJsonArray CollisionFindings;
int32 AuditedEmitters = 0;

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

		AuditedEmitters += 1;
		TArray<FNiagaraModuleStackEntry> Modules = NiagaraAudit::GetEmitterModuleStack(Handles[EmitterIdx]);
		for (int32 ModIdx = 0; ModIdx < Modules.Num(); ++ModIdx)
		{
			if (!Modules[ModIdx].bIsEnabled)
			{
				continue;
			}

			FString DisplayName = Modules[ModIdx].FunctionDisplayName;
			if (DisplayName.Contains("Collision") || DisplayName.Contains("RayTrace") || DisplayName.Contains("DistanceField"))
			{
				FJsonObject Entry;
				Entry.SetStringField("systemPath", System.GetPathName());
				Entry.SetStringField("emitterName", Handles[EmitterIdx].GetName().ToString());
				Entry.SetStringField("moduleName", DisplayName);
				Entry.SetStringField("scriptPath", Modules[ModIdx].ScriptAssetPath);
				Entry.SetStringField("stage", Modules[ModIdx].UsageStageName);
				CollisionFindings.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedAmbientEmitters", AuditedEmitters);
Report.SetNumberField("collisionModuleCount", CollisionFindings.Num());
Report.SetArrayField("collisionFindings", CollisionFindings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} ambient Niagara emitters; found {} active collision modules.", AuditedEmitters, CollisionFindings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
