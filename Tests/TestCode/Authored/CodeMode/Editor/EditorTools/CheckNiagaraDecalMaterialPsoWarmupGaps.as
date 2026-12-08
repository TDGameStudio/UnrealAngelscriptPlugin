/**
 * @version v1
 * @summary Cross-references /Game Niagara systems and deferred decal materials against FShaderPipelineCache to detect first-frame VFX hitch gaps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-decal-material-pso-warmup-gaps
 */
/**
 * @begin check-niagara-decal-material-pso-warmup-gaps
 * @summary Collects materials referenced by NiagaraSystem assets and flags those absent from the bundled PSO cache.
 * @topic CodeMode
 */
TArray<FAssetData> NiagaraAssets;
FTopLevelAssetPath NiagaraClass(FName("/Script/Niagara"), FName("NiagaraSystem"));
IAssetRegistry::GetAssetsByClass(NiagaraClass, NiagaraAssets);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;

TMap<FString, bool> CheckedMaterials;
FJsonArray UncachedVfxMaterials;
int32 SystemsAudited = 0;

for (int32 i = 0; i < NiagaraAssets.Num() && SystemsAudited < 200; ++i)
{
	FString SysPkg = NiagaraAssets[i].PackageName.ToString();
	if (!SysPkg.StartsWith("/Game/"))
	{
		continue;
	}

	SystemsAudited += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(NiagaraAssets[i].PackageName, DepOptions, Deps);

	for (int32 d = 0; d < Deps.Num(); ++d)
	{
		FString DepPkg = Deps[d].ToString();
		if (!DepPkg.StartsWith("/Game/") || CheckedMaterials.Contains(DepPkg))
		{
			continue;
		}
		if (!DepPkg.Contains("/Materials/") && !DepPkg.Contains("M_") && !DepPkg.Contains("MI_"))
		{
			continue;
		}

		CheckedMaterials.Add(DepPkg, true);
		if (!ShaderPipelineCache::HasMaterialPsoCoverage(DepPkg))
		{
			FJsonObject Gap;
			Gap.SetStringField("materialPackage", DepPkg);
			Gap.SetStringField("referencedByNiagara", SysPkg);
			UncachedVfxMaterials.AddObject(Gap);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", UncachedVfxMaterials.Num() == 0);
Report.SetNumberField("niagaraSystemsAudited", SystemsAudited);
Report.SetNumberField("uniqueVfxMaterialsChecked", CheckedMaterials.Num());
Report.SetNumberField("uncachedVfxMaterialCount", UncachedVfxMaterials.Num());
Report.SetArrayField("uncachedVfxMaterials", UncachedVfxMaterials);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Niagara systems ({} unique VFX materials): {} missing PSO warm-up.", SystemsAudited, CheckedMaterials.Num(), UncachedVfxMaterials.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
