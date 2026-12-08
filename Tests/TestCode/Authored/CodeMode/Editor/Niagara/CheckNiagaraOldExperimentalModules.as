/**
 * @version v1
 * @summary Scans UNiagaraGraph module call nodes for deprecated or experimental Niagara scripts and lists recommended replacements.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-old-experimental-modules
 */
/**
 * @begin check-niagara-old-experimental-modules
 * @summary Collects all deprecated or experimental UNiagaraScript references in active emitter stacks across /Game/VFX.
 * @topic CodeMode
 */
TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray DeprecatedUsages;
TMap<FString, int32> UsageByScript;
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
		TArray<FNiagaraModuleStackEntry> Modules = NiagaraAudit::GetEmitterModuleStack(Handles[EmitterIdx]);
		for (int32 ModIdx = 0; ModIdx < Modules.Num(); ++ModIdx)
		{
			if (!Modules[ModIdx].bIsDeprecated && !Modules[ModIdx].bIsExperimental)
			{
				continue;
			}

			int32 PrevCount = 0;
			UsageByScript.Find(Modules[ModIdx].ScriptAssetPath, PrevCount);
			UsageByScript.Add(Modules[ModIdx].ScriptAssetPath, PrevCount + 1);

			FJsonObject Entry;
			Entry.SetStringField("systemPath", System.GetPathName());
			Entry.SetStringField("emitterName", Handles[EmitterIdx].GetName().ToString());
			Entry.SetStringField("moduleName", Modules[ModIdx].FunctionDisplayName);
			Entry.SetStringField("scriptPath", Modules[ModIdx].ScriptAssetPath);
			Entry.SetBoolField("deprecated", Modules[ModIdx].bIsDeprecated);
			Entry.SetBoolField("experimental", Modules[ModIdx].bIsExperimental);
			Entry.SetStringField("deprecationMessage", Modules[ModIdx].DeprecationMessage);
			DeprecatedUsages.AddObject(Entry);
		}
	}
}

FJsonObject ScriptHistogram;
for (auto& __Pair : UsageByScript)
{
	auto ScriptPath = __Pair.Key;
	auto UseCount = __Pair.Value;
	ScriptHistogram.SetNumberField(ScriptPath, UseCount);
}

FJsonObject Report;
Report.SetNumberField("auditedSystems", AuditedSystems);
Report.SetNumberField("deprecatedUsageCount", DeprecatedUsages.Num());
Report.SetObjectField("usageByScript", ScriptHistogram);
Report.SetArrayField("deprecatedUsages", DeprecatedUsages);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Niagara systems; found {} deprecated or experimental module usages.", AuditedSystems, DeprecatedUsages.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
