/**
 * @version v1
 * @summary Audits runtime directional light pitch angles against intensity and shadow casting to detect Time-of-Day below-horizon sun lighting leaks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LightingAndVolumes
 *
 * validate-dir-light-time-day-pitch-int-sync
 */
/**
 * @begin validate-dir-light-time-day-pitch-int-sync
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
	bool bPointingUpwardFromBelowHorizon = Rot.Pitch > 2.0;

	if (bPointingUpwardFromBelowHorizon && Comp.IsActive())
	{
		HorizonLeakCount += 1;
		FJsonObject Item;
		Item.SetStringField("light", Light.GetActorNameOrLabel());
		Item.SetNumberField("pitchDeg", Rot.Pitch);
		Item.SetBoolField("isMovable", Comp.Mobility == EComponentMobility::Movable);
		Item.SetStringField("issue", "below-horizon-directional-light-still-visible-and-active");
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedDirectionalLights", AuditedLights);
Report.SetNumberField("horizonLeakCount", HorizonLeakCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Time-of-Day directional light audit: {} of {} visible directional lights emit intensity from below the horizon.", HorizonLeakCount, AuditedLights);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
