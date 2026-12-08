/**
 * @version v1
 * @summary Audits Niagara systems missing a UNiagaraEffectType assignment required for distance culling and instance-count scalability.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-system-effect-type-assignment
 */
/**
 * @begin check-niagara-system-effect-type-assignment
 * @summary Lists UNiagaraSystem assets without an assigned UNiagaraEffectType and groups counts by VFX folder.
 * @topic CodeMode
 */
TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray MissingEffectTypes;
TMap<FString, int32> MissingByFolder;
int32 AuditedSystems = 0;

for (int32 Index = 0; Index < NiagaraAssets.Num(); ++Index)
{
	UNiagaraSystem System = Cast<UNiagaraSystem>(NiagaraAssets[Index].GetAsset());
	if (System == nullptr)
	{
		continue;
	}

	AuditedSystems += 1;
	UNiagaraEffectType EffectType = System.GetEffectType();
	if (EffectType == nullptr)
	{
		FString FolderPath = NiagaraAssets[Index].PackagePath.ToString();
		int32 CurrentCount = 0;
		MissingByFolder.Find(FolderPath, CurrentCount);
		MissingByFolder.Add(FolderPath, CurrentCount + 1);

		FJsonObject Entry;
		Entry.SetStringField("systemPath", System.GetPathName());
		Entry.SetStringField("folder", FolderPath);
		Entry.SetNumberField("emitterCount", System.GetEmitterHandles().Num());
		MissingEffectTypes.AddObject(Entry);
	}
}

FJsonObject FolderBreakdown;
for (auto& __Pair : MissingByFolder)
{
	auto Folder = __Pair.Key;
	auto Count = __Pair.Value;
	FolderBreakdown.SetNumberField(Folder, Count);
}

FJsonObject Report;
Report.SetNumberField("auditedSystems", AuditedSystems);
Report.SetNumberField("missingEffectTypeCount", MissingEffectTypes.Num());
Report.SetObjectField("missingByFolder", FolderBreakdown);
Report.SetArrayField("missingSystems", MissingEffectTypes);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Niagara systems; {} lack a UNiagaraEffectType assignment.", AuditedSystems, MissingEffectTypes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
