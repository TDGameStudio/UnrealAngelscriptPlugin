/**
 * @version v1
 * @summary Audits UNiagaraSystem assets for GPU Simulation Stages, distance-field collision modules, and excessive particle budgets incompatible with Mobile ES3.1.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-mobile-niagara-gpu-sim-stage-particle-cap
 */
/**
 * @begin check-mobile-niagara-gpu-sim-stage-particle-cap
 * @summary Inspects UNiagaraSystem emitters under /Game/VFX for GPU SimStages, mesh distance field queries, and emitter MaxParticles caps exceeding 500 on mobile.
 * @topic CodeMode
 */
TArray<FAssetData> VfxAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), VfxAssets, true);

const int32 MobileMaxParticlesPerEmitter = 500;
int32 SystemsChecked = 0;
int32 GpuSimStageViolations = 0;
int32 DistanceFieldViolations = 0;
int32 OverParticleCapCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < VfxAssets.Num(); ++Index)
{
	FAssetData Asset = VfxAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("NiagaraSystem"))
	{
		continue;
	}

	UObject SystemObj = Asset.GetAsset();
	if (SystemObj == nullptr)
	{
		continue;
	}

	SystemsChecked += 1;
	int32 EmitterCount = 0;
	int32 PeakEmitterParticles = 0;
	bool bUsesGpuSimStages = false;
	bool bUsesDistanceFieldCollision = false;
	NiagaraAudit::GetMobileCompatibilityStats(SystemObj, EmitterCount, PeakEmitterParticles, bUsesGpuSimStages, bUsesDistanceFieldCollision);

	bool bOverParticles = PeakEmitterParticles > MobileMaxParticlesPerEmitter;
	if (bUsesGpuSimStages)
	{
		GpuSimStageViolations += 1;
	}
	if (bUsesDistanceFieldCollision)
	{
		DistanceFieldViolations += 1;
	}
	if (bOverParticles)
	{
		OverParticleCapCount += 1;
	}

	if (bUsesGpuSimStages || bUsesDistanceFieldCollision || bOverParticles)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Hit.SetNumberField("emitterCount", EmitterCount);
		Hit.SetNumberField("peakEmitterParticles", PeakEmitterParticles);
		Hit.SetBoolField("usesGpuSimStages", bUsesGpuSimStages);
		Hit.SetBoolField("usesDistanceFieldCollision", bUsesDistanceFieldCollision);
		Violations.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("niagaraSystemsChecked", SystemsChecked);
Report.SetNumberField("gpuSimStageViolationCount", GpuSimStageViolations);
Report.SetNumberField("distanceFieldViolationCount", DistanceFieldViolations);
Report.SetNumberField("overParticleCapCount", OverParticleCapCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mobile Niagara audit flagged {} systems ({} GPU SimStages, {} DF collisions, {} over {} particles).", Violations.Num(), GpuSimStageViolations, DistanceFieldViolations, OverParticleCapCount, MobileMaxParticlesPerEmitter);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mobile Niagara audit passed across {} NiagaraSystems.", SystemsChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
