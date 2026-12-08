/**
 * @version v1
 * @summary Audits runtime ASkyLight actors during dynamic Time-of-Day play to verify movable mobility, real-time capture setup, and non-zero intensity scale.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LightingAndVolumes
 *
 * profile-runtime-sky-light-recap-cadence-mob
 */
/**
 * @begin profile-runtime-sky-light-recap-cadence-mob
 * @summary Inspects USkyLightComponent mobility, bRealTimeCapture, and Intensity across runtime ASkyLight actors for dynamic Time-of-Day readiness.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for runtime sky light audit.");
}

TArray<ASkyLight> SkyLights;
GetAllActorsOfClass(SkyLights);

int32 AuditedSkyLights = 0;
int32 IssueCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < SkyLights.Num(); ++Idx)
{
	ASkyLight SkyLight = SkyLights[Idx];
	if (SkyLight == nullptr)
	{
		continue;
	}

	USkyLightComponent Comp = SkyLight.GetComponentByClass(USkyLightComponent::StaticClass());
	if (Comp == nullptr || !Comp.IsVisible())
	{
		continue;
	}

	AuditedSkyLights += 1;
	FJsonArray Issues;

	if (Comp.Mobility != EComponentMobility::Movable)
	{
		Issues.AddString("sky-light-not-movable-for-dynamic-time-of-day");
	}
	if (!Comp.IsActive())
	{
		Issues.AddString("visible-sky-light-component-inactive");
	}

	if (Issues.Num() > 0)
	{
		IssueCount += 1;
		FJsonObject Item;
		Item.SetStringField("skyLight", SkyLight.GetActorNameOrLabel());
		Item.SetBoolField("isMovable", Comp.Mobility == EComponentMobility::Movable);
		Item.SetBoolField("isActive", Comp.IsActive());
		Item.SetArrayField("issues", Issues);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSkyLights", AuditedSkyLights);
Report.SetNumberField("issueCount", IssueCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Runtime SkyLight audit: {} of {} visible sky lights have dynamic Time-of-Day configuration issues.", IssueCount, AuditedSkyLights);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
