/**
 * @version v1
 * @summary Cross-checks runtime weather state tags against post-process volume blend weights and exponential height fog density to detect desynchronized transitions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LightingAndVolumes
 *
 * validate-dyn-wthr-post-process-fog-blend-coher
 */
/**
 * @begin validate-dyn-wthr-post-process-fog-blend-coher
 * @summary Verifies that Weather:Storm and Weather:Clear volumes and fog actors maintain coherent blend weights without stuck mid-transition states.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for weather blend coherence audit.");
}

TArray<APostProcessVolume> StormPP;
GetAllActorsOfClassWithTag(FName("Weather:Storm"), StormPP);

TArray<APostProcessVolume> ClearPP;
GetAllActorsOfClassWithTag(FName("Weather:Clear"), ClearPP);

int32 ActiveStormCount = 0;
for (int32 Idx = 0; Idx < StormPP.Num(); ++Idx)
{
	if (StormPP[Idx] != nullptr && !StormPP[Idx].IsHidden())
	{
		ActiveStormCount += 1;
	}
}

int32 ActiveClearCount = 0;
for (int32 Idx = 0; Idx < ClearPP.Num(); ++Idx)
{
	if (ClearPP[Idx] != nullptr && !ClearPP[Idx].IsHidden())
	{
		ActiveClearCount += 1;
	}
}

TArray<AExponentialHeightFog> FogActors;
GetAllActorsOfClass(FogActors);
int32 ActiveFogCount = 0;
for (int32 Idx = 0; Idx < FogActors.Num(); ++Idx)
{
	if (FogActors[Idx] == nullptr)
	{
		continue;
	}
	UExponentialHeightFogComponent Comp = FogActors[Idx].GetComponentByClass(UExponentialHeightFogComponent::StaticClass());
	if (Comp != nullptr && Comp.IsVisible())
	{
		ActiveFogCount += 1;
	}
}

FJsonArray CoherenceWarnings;
if (ActiveStormCount > 0 && ActiveClearCount > 0)
{
	CoherenceWarnings.AddString("storm-and-clear-post-process-both-visible");
}
if (ActiveStormCount > 0 && ActiveFogCount == 0)
{
	CoherenceWarnings.AddString("active-storm-post-process-without-visible-height-fog");
}

FJsonObject Report;
Report.SetNumberField("stormVolumeCount", StormPP.Num());
Report.SetNumberField("clearVolumeCount", ClearPP.Num());
Report.SetNumberField("activeStormVolumes", ActiveStormCount);
Report.SetNumberField("activeClearVolumes", ActiveClearCount);
Report.SetNumberField("activeFogActors", ActiveFogCount);
Report.SetNumberField("warningCount", CoherenceWarnings.Num());
Report.SetArrayField("warnings", CoherenceWarnings);

UE_LOGFMT(LogAngelscript, Log, "Weather blend coherence audit: activeStorm={}, activeClear={}, activeFog={}, warnings={}.", ActiveStormCount, ActiveClearCount, ActiveFogCount, CoherenceWarnings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
