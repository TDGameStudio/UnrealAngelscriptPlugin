/**
 * @version v1
 * @summary Audits sky light actors for duplicate active instances, real-time capture overhead, and lower hemisphere settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-sky-light-real-time-capture-and-mobility
 */
/**
 * @begin check-sky-light-real-time-capture-and-mobility
 * @summary Inspects all sky light components via FPropertyBridge for real-time capture flags, source types, and duplicate active sky lights.
 * @topic CodeMode
 */
TArray<ASkyLight> SkyLights;
GetAllActorsOfClass(SkyLights);

int32 ActiveSkyLights = 0;
int32 RealTimeCaptureCount = 0;
FJsonArray SkyEntries;

for (int32 Index = 0; Index < SkyLights.Num(); ++Index)
{
	ASkyLight SkyActor = SkyLights[Index];
	if (SkyActor == nullptr || SkyActor.IsHidden())
	{
		continue;
	}

	TArray<USkyLightComponent> Comps;
	SkyActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		USkyLightComponent SkyComp = Comps[CompIdx];
		if (SkyComp == nullptr || !SkyComp.IsVisible())
		{
			continue;
		}

		ActiveSkyLights += 1;
		FString RealTimeCapture = CodeMode::Reflection::GetPropertyText(SkyComp, "bRealTimeCapture");
		FString SourceType = CodeMode::Reflection::GetPropertyText(SkyComp, "SourceType");
		FString LowerSolid = CodeMode::Reflection::GetPropertyText(SkyComp, "bLowerHemisphereIsBlack");

		if (RealTimeCapture == "True")
		{
			RealTimeCaptureCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("actor", SkyActor.GetActorNameOrLabel());
		Item.SetNumberField("intensity", SkyComp.Intensity);
		Item.SetStringField("realTimeCapture", RealTimeCapture);
		Item.SetStringField("sourceType", SourceType);
		Item.SetStringField("lowerHemisphereIsBlack", LowerSolid);
		Item.SetBoolField("isMovable", SkyComp.Mobility == EComponentMobility::Movable);
		SkyEntries.AddObject(Item);
	}
}

bool bDuplicateSkyLights = ActiveSkyLights > 1;
if (bDuplicateSkyLights)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} active SkyLight actors in the same world; only one active SkyLight is supported.", ActiveSkyLights);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} active SkyLight ({} using RealTimeCapture).", ActiveSkyLights, RealTimeCaptureCount);
}

FJsonObject Report;
Report.SetNumberField("activeSkyLightCount", ActiveSkyLights);
Report.SetNumberField("realTimeCaptureCount", RealTimeCaptureCount);
Report.SetBoolField("hasDuplicateSkyLights", bDuplicateSkyLights);
Report.SetArrayField("skyLights", SkyEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
