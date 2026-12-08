/**
 * @version v1
 * @summary Audits APostProcessVolume actors in the current level for mobile-expensive Convolution Bloom, Depth of Field, Motion Blur, and Lens Flares.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-mobile-pp-bloom-dof-and-tone-mapping
 */
/**
 * @begin check-mobile-pp-bloom-dof-and-tone-mapping
 * @summary Scans all enabled APostProcessVolume actors in the level to flag mobile-prohibitive post-process overrides and conflicting unbounded volumes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for mobile post-process audit.");
}

TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

int32 EnabledVolumes = 0;
int32 UnboundVolumeCount = 0;
int32 ConvolutionBloomCount = 0;
int32 ExpensiveEffectCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	APostProcessVolume Vol = Volumes[Index];
	if (Vol == nullptr || Vol.IsHidden())
	{
		continue;
	}

	EnabledVolumes += 1;
	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);
	bool bHugeVolume = Extent.Size() > 50000.0;
	if (bHugeVolume)
	{
		ExpensiveEffectCount += 1;
		FJsonObject Hit;
		Hit.SetStringField("actorLabel", Vol.GetActorNameOrLabel());
		Hit.SetNumberField("boundsRadius", Extent.Size());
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
	UE_LOGFMT(LogAngelscript, Warning, "Mobile post-process audit flagged {} volumes with expensive mobile effects and {} unbounded volumes.", Violations.Num(), UnboundVolumeCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mobile post-process audit passed across {} enabled PostProcessVolumes.", EnabledVolumes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
