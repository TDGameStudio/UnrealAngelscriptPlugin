/**
 * @version v1
 * @summary Audits APostProcessVolume actors in the current level for mobile-expensive Convolution Bloom, Depth of Field, Motion Blur, and Lens Flares.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-mobile-post-process-bloom-dof-and-tone-mapping
 */
/**
 * @begin audit-mobile-post-process-bloom-dof-and-tone-mapping
 * @summary Scans all enabled APostProcessVolume actors in the level to flag mobile-prohibitive post-process overrides and conflicting unbounded volumes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for mobile post-process audit.");
}

TArray<AActor> Volumes;
GetAllActorsOfClass(APostProcessVolume::StaticClass(), Volumes);

int32 EnabledVolumes = 0;
int32 UnboundVolumeCount = 0;
int32 ConvolutionBloomCount = 0;
int32 ExpensiveEffectCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	APostProcessVolume Vol = Cast<APostProcessVolume>(Volumes[Index]);
	if (Vol == nullptr || !Vol.bEnabled)
	{
		continue;
	}

	EnabledVolumes += 1;
	if (Vol.bUnbound)
	{
		UnboundVolumeCount += 1;
	}

	FPostProcessSettings Settings = Vol.Settings;
	bool bUsesConvolutionBloom = Settings.bOverride_BloomMethod && Settings.BloomMethod == EBloomMethod::BM_FFT;
	bool bUsesMotionBlur = Settings.bOverride_MotionBlurAmount && Settings.MotionBlurAmount > 0.01f;
	bool bUsesLensFlare = Settings.bOverride_LensFlareIntensity && Settings.LensFlareIntensity > 0.01f;
	bool bUsesSsr = Settings.bOverride_ScreenSpaceReflectionIntensity && Settings.ScreenSpaceReflectionIntensity > 0.01f;
	bool bUsesDof = Settings.bOverride_DepthOfFieldFocalDistance && Settings.DepthOfFieldFstop < 8.0f;

	if (bUsesConvolutionBloom)
	{
		ConvolutionBloomCount += 1;
	}
	if (bUsesMotionBlur || bUsesLensFlare || bUsesSsr || bUsesDof)
	{
		ExpensiveEffectCount += 1;
	}

	if (bUsesConvolutionBloom || bUsesMotionBlur || bUsesLensFlare || bUsesSsr || bUsesDof)
	{
		FJsonObject Hit;
		Hit.SetStringField("actorLabel", Vol.GetActorNameOrLabel());
		Hit.SetBoolField("isUnbound", Vol.bUnbound);
		Hit.SetNumberField("priority", Vol.Priority);
		Hit.SetBoolField("convolutionBloom", bUsesConvolutionBloom);
		Hit.SetBoolField("motionBlur", bUsesMotionBlur);
		Hit.SetBoolField("lensFlare", bUsesLensFlare);
		Hit.SetBoolField("screenSpaceReflections", bUsesSsr);
		Hit.SetBoolField("depthOfField", bUsesDof);
		Violations.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("enabledVolumesChecked", EnabledVolumes);
Report.SetNumberField("unboundVolumeCount", UnboundVolumeCount);
Report.SetNumberField("convolutionBloomCount", ConvolutionBloomCount);
Report.SetNumberField("expensiveEffectVolumeCount", ExpensiveEffectCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0 || UnboundVolumeCount > 1)
{
	Warning(f"Mobile post-process audit flagged {Violations.Num()} volumes with expensive mobile effects and {UnboundVolumeCount} unbounded volumes.");
}
else
{
	Log(f"Mobile post-process audit passed across {EnabledVolumes} enabled PostProcessVolumes.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
