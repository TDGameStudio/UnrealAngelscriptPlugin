/**
 * @version v1
 * @summary Audits SkyLight cubemap source validity, resolution budget, and lower-hemisphere occlusion settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-sky-light-cubemap-and-lower-hemisphere-setup
 */
/**
 * @begin audit-sky-light-cubemap-and-lower-hemisphere-setup
 * @summary Inspects every ASkyLight for missing specified cubemap assets, oversized cubemap resolution, and lower-hemisphere black leak settings.
 * @topic CodeMode
 */
TArray<ASkyLight> SkyLights;
GetAllActorsOfClass(SkyLights);

int32 MissingCubemapCount = 0;
int32 HighResCubemapCount = 0;
int32 UnboundedLowerHemiCount = 0;
FJsonArray SkyLightDetails;

for (int32 Index = 0; Index < SkyLights.Num(); ++Index)
{
	ASkyLight SkyActor = SkyLights[Index];
	if (SkyActor == nullptr || SkyActor.LightComponent == nullptr)
	{
		continue;
	}

	USkyLightComponent Comp = SkyActor.LightComponent;
	bool bSpecifiedCubemap = Comp.SourceType == ESkyLightSourceType::SLS_SpecifiedCubemap;
	bool bHasCubemapAsset = Comp.Cubemap != nullptr;
	int32 Resolution = Comp.CubemapResolution;
	bool bLowerBlack = Comp.bLowerHemisphereIsBlack;
	bool bRealTime = Comp.bRealTimeCapture;

	FJsonArray Warnings;
	if (bSpecifiedCubemap && !bHasCubemapAsset)
	{
		MissingCubemapCount += 1;
		Warnings.AddString("SourceType is SLS_SpecifiedCubemap but Cubemap asset is null.");
	}
	if (Resolution > 256)
	{
		HighResCubemapCount += 1;
		Warnings.AddString(f"CubemapResolution ({Resolution}) exceeds 256 recommended diffuse/specular convolution budget.");
	}
	if (!bLowerBlack && !bRealTime)
	{
		UnboundedLowerHemiCount += 1;
		Warnings.AddString("LowerHemisphereIsBlack is false on non-realtime SkyLight, risking upward light leaks in interiors.");
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", SkyActor.GetActorNameOrLabel());
	Entry.SetBoolField("usesSpecifiedCubemap", bSpecifiedCubemap);
	Entry.SetBoolField("hasCubemapAsset", bHasCubemapAsset);
	Entry.SetNumberField("cubemapResolution", Resolution);
	Entry.SetBoolField("lowerHemisphereIsBlack", bLowerBlack);
	Entry.SetBoolField("realTimeCapture", bRealTime);
	Entry.SetArrayField("warnings", Warnings);
	SkyLightDetails.AddObject(Entry);
}

Log(f"Audited {SkyLights.Num()} SkyLight actors: {MissingCubemapCount} missing cubemaps, {HighResCubemapCount} high-res, {UnboundedLowerHemiCount} lower-hemi leaks.");

FJsonObject Report;
Report.SetNumberField("skyLightCount", SkyLights.Num());
Report.SetNumberField("missingCubemapCount", MissingCubemapCount);
Report.SetNumberField("highResCubemapCount", HighResCubemapCount);
Report.SetNumberField("unboundedLowerHemiCount", UnboundedLowerHemiCount);
Report.SetArrayField("skyLights", SkyLightDetails);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
