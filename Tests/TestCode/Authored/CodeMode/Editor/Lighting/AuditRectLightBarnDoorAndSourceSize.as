/**
 * @version v1
 * @summary Audits rect light source dimensions and barn door settings to prevent area-light culling issues and shading artifacts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-rect-light-barn-door-and-source-size
 */
/**
 * @begin audit-rect-light-barn-door-and-source-size
 * @summary Checks rect light components for source dimensions exceeding attenuation radius or extreme barn door parameters.
 * @topic CodeMode
 */
const float MaxSourceToRadiusRatio = 1.5;
const float MaxBarnDoorLength = 200.0;

TArray<ARectLight> RectLights;
GetAllActorsOfClass(RectLights);

int32 AuditedCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < RectLights.Num(); ++Index)
{
	ARectLight RectActor = RectLights[Index];
	if (RectActor == nullptr || RectActor.IsHidden())
	{
		continue;
	}

	TArray<URectLightComponent> Comps;
	RectActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		URectLightComponent RectComp = Comps[CompIdx];
		if (RectComp == nullptr || !RectComp.IsVisible())
		{
			continue;
		}

		AuditedCount += 1;
		float MaxDim = Math::Max(RectComp.SourceWidth, RectComp.SourceHeight);
		float SafeRadius = Math::Max(RectComp.AttenuationRadius, 1.0);
		float Ratio = MaxDim / SafeRadius;

		bool bOversizedSource = Ratio > MaxSourceToRadiusRatio;
		bool bExtremeBarnDoor = RectComp.BarnDoorLength > MaxBarnDoorLength || RectComp.BarnDoorAngle < 1.0;

		if (bOversizedSource || bExtremeBarnDoor)
		{
			FJsonObject Item;
			Item.SetStringField("actor", RectActor.GetActorNameOrLabel());
			Item.SetNumberField("sourceWidth", RectComp.SourceWidth);
			Item.SetNumberField("sourceHeight", RectComp.SourceHeight);
			Item.SetNumberField("attenuationRadius", RectComp.AttenuationRadius);
			Item.SetNumberField("barnDoorAngle", RectComp.BarnDoorAngle);
			Item.SetNumberField("barnDoorLength", RectComp.BarnDoorLength);
			Item.SetBoolField("oversizedSource", bOversizedSource);
			Item.SetBoolField("extremeBarnDoor", bExtremeBarnDoor);
			Violations.AddObject(Item);
		}
	}
}

Log(f"Audited {AuditedCount} rect lights; found {Violations.Num()} source-size or barn-door warnings.");

FJsonObject Report;
Report.SetNumberField("auditedRectLights", AuditedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
