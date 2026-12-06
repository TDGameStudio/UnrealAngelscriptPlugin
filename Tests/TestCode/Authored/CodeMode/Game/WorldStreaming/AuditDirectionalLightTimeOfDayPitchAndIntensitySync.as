/**
 * @version v1
 * @summary Audits runtime directional light pitch angles against intensity and shadow casting to detect Time-of-Day below-horizon sun lighting leaks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:LightingAndVolumes
 *
 * audit-directional-light-time-of-day-pitch-and-intensity-sync
 */
/**
 * @begin audit-directional-light-time-of-day-pitch-and-intensity-sync
 * @summary Inspects ADirectionalLight rotation pitch and UDirectionalLightComponent intensity at runtime to catch lit below-horizon sun leaks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for Time-of-Day directional light audit.");
}

TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);

int32 AuditedLights = 0;
int32 HorizonLeakCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < DirLights.Num(); ++Idx)
{
	ADirectionalLight Light = DirLights[Idx];
	if (Light == nullptr)
	{
		continue;
	}

	UDirectionalLightComponent Comp = Light.GetComponentByClass(UDirectionalLightComponent::StaticClass());
	if (Comp == nullptr || !Comp.IsVisible())
	{
		continue;
	}

	AuditedLights += 1;
	FRotator Rot = Light.GetActorRotation();
	float32 Intensity = Comp.Intensity;
	bool bPointingUpwardFromBelowHorizon = Rot.Pitch > 2.0;

	if (bPointingUpwardFromBelowHorizon && Intensity > 0.05f)
	{
		HorizonLeakCount += 1;
		FJsonObject Item;
		Item.SetStringField("light", Light.GetActorNameOrLabel());
		Item.SetNumberField("pitchDeg", Rot.Pitch);
		Item.SetNumberField("intensity", Intensity);
		Item.SetBoolField("castShadows", Comp.CastShadows);
		Item.SetStringField("issue", "below-horizon-directional-light-still-emitting-intensity");
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedDirectionalLights", AuditedLights);
Report.SetNumberField("horizonLeakCount", HorizonLeakCount);
Report.SetArrayField("findings", Findings);

Log(f"Time-of-Day directional light audit: {HorizonLeakCount} of {AuditedLights} visible directional lights emit intensity from below the horizon.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
