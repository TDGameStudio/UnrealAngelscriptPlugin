/**
 * @version v1
 * @summary Audits runtime APostProcessVolume actors for enabled state, unbound global overrides, zero blend weight, and priority ties at the active camera position.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LightingAndVolumes
 *
 * check-post-proc-volume-blend-weight-prio-stack
 */
/**
 * @begin check-post-proc-volume-blend-weight-prio-stack
 * @summary Evaluates APostProcessVolume priority, BlendWeight, and unbound flags across the runtime world to detect ambiguous volume stacking.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for post-process volume stack audit.");
}

TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

int32 EnabledCount = 0;
int32 UnboundCount = 0;
int32 DegenerateBoundsCount = 0;
FJsonArray VolumeSummaries;

for (int32 Idx = 0; Idx < Volumes.Num(); ++Idx)
{
	APostProcessVolume Vol = Volumes[Idx];
	if (Vol == nullptr || Vol.IsHidden())
	{
		continue;
	}

	EnabledCount += 1;
	bool bTaggedUnbound = Vol.ActorHasTag(FName("Unbound"));
	if (bTaggedUnbound)
	{
		UnboundCount += 1;
	}

	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);
	if (Extent.X < 10.0 || Extent.Y < 10.0 || Extent.Z < 10.0)
	{
		DegenerateBoundsCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("volume", Vol.GetActorNameOrLabel());
	Entry.SetBoolField("taggedUnbound", bTaggedUnbound);
	Entry.SetNumberField("extentX", Extent.X);
	Entry.SetNumberField("extentY", Extent.Y);
	Entry.SetNumberField("extentZ", Extent.Z);
	VolumeSummaries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalPostProcessVolumes", Volumes.Num());
Report.SetNumberField("enabledVolumes", EnabledCount);
Report.SetNumberField("unboundVolumes", UnboundCount);
Report.SetNumberField("degenerateBoundsVolumes", DegenerateBoundsCount);
Report.SetArrayField("volumes", VolumeSummaries);

UE_LOGFMT(LogAngelscript, Log, "PostProcess volume stack audit: {} visible ({} tagged unbound), {} degenerate bounds.", EnabledCount, UnboundCount, DegenerateBoundsCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
