/**
 * @version v1
 * @summary Configures a cozy interior fireplace lighting rig contrasting warm amber hearth light against cool moonlight window fills.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:EditorLevelEditing
 *
 * configure-cozy-interior-fireplace-warmth-rig
 */
/**
 * @begin configure-cozy-interior-fireplace-warmth-rig
 * @summary Spawns a warm 2200K hearth core light and floor bounce fill at HearthAnchor while placing cool 7800K moonlight RectLights at tagged WindowPortal anchors.
 * @topic CodeMode
 */
TArray<AActor> HearthAnchors;
GetAllActorsOfClassWithTag(FName("HearthAnchor"), HearthAnchors);
FVector HearthPos = (HearthAnchors.Num() > 0 && HearthAnchors[0] != nullptr) ? HearthAnchors[0].GetActorLocation() : FVector(0.0, -320.0, 55.0);
FRotator HearthRot = (HearthAnchors.Num() > 0 && HearthAnchors[0] != nullptr) ? HearthAnchors[0].GetActorRotation() : FRotator::ZeroRotator;

int32 WarmLightsSpawned = 0;
int32 CoolWindowLightsSpawned = 0;

// 1. Primary hearth fire PointLight (2200K warm amber)
APointLight FireCore = Cast<APointLight>(Actor::SpawnActor(APointLight::StaticClass(), HearthPos + FVector(0.0, 0.0, 15.0), FRotator::ZeroRotator));
if (FireCore != nullptr)
{
	FireCore.Modify();
	FireCore.SetActorLabel("CozyRig_HearthFireCore");
	FireCore.Tags.Add(FName("MoodLightingRig"));
	FireCore.Tags.Add(FName("FlickerProfile:GentleEmbers"));
	if (FireCore.PointLightComponent != nullptr)
	{
		FireCore.PointLightComponent.SetIntensity(3200.0);
		FireCore.PointLightComponent.SetAttenuationRadius(780.0);
		FireCore.PointLightComponent.SetLightColor(FLinearColor(1.0, 0.48, 0.14, 1.0));
		CodeMode::Reflection::SetPropertyText(FireCore.PointLightComponent, "SourceRadius", "22.0");
		CodeMode::Reflection::SetPropertyText(FireCore.PointLightComponent, "bUseTemperature", "True");
		CodeMode::Reflection::SetPropertyText(FireCore.PointLightComponent, "Temperature", "2200.0");
	}
	WarmLightsSpawned += 1;
}

// 2. Soft floor-bounce RectLight projecting warm fire glow deeper into the living space
FVector HearthForward = HearthRot.RotateVector(FVector::ForwardVector);
ARectLight HearthBounce = Cast<ARectLight>(Actor::SpawnActor(ARectLight::StaticClass(), HearthPos + (HearthForward * 65.0) + FVector(0.0, 0.0, 35.0), HearthRot + FRotator(12.0, 0.0, 0.0)));
if (HearthBounce != nullptr)
{
	HearthBounce.Modify();
	HearthBounce.SetActorLabel("CozyRig_HearthRoomBounce");
	HearthBounce.Tags.Add(FName("MoodLightingRig"));
	if (HearthBounce.RectLightComponent != nullptr)
	{
		HearthBounce.RectLightComponent.SetIntensity(1450.0);
		HearthBounce.RectLightComponent.SetSourceWidth(110.0);
		HearthBounce.RectLightComponent.SetSourceHeight(75.0);
		HearthBounce.RectLightComponent.SetAttenuationRadius(950.0);
		HearthBounce.RectLightComponent.SetLightColor(FLinearColor(1.0, 0.58, 0.24, 1.0));
		CodeMode::Reflection::SetPropertyText(HearthBounce.RectLightComponent, "bCastShadows", "False");
	}
	WarmLightsSpawned += 1;
}

// 3. Cool moonlight window fill RectLights on WindowPortal anchors for warm-vs-cool contrast
TArray<AActor> WindowPortals;
GetAllActorsOfClassWithTag(FName("WindowPortal"), WindowPortals);
for (int32 WIdx = 0; WIdx < WindowPortals.Num(); ++WIdx)
{
	AActor Win = WindowPortals[WIdx];
	if (Win == nullptr) continue;

	ARectLight MoonFill = Cast<ARectLight>(Actor::SpawnActor(ARectLight::StaticClass(), Win.GetActorLocation(), Win.GetActorRotation() + FRotator(-18.0, 0.0, 0.0)));
	if (MoonFill != nullptr)
	{
		MoonFill.Modify();
		MoonFill.SetActorLabel(FString::Format("CozyRig_WindowMoonFill_{}", WIdx));
		MoonFill.Tags.Add(FName("MoodLightingRig"));
		if (MoonFill.RectLightComponent != nullptr)
		{
			MoonFill.RectLightComponent.SetIntensity(680.0);
			MoonFill.RectLightComponent.SetSourceWidth(140.0);
			MoonFill.RectLightComponent.SetSourceHeight(175.0);
			MoonFill.RectLightComponent.SetAttenuationRadius(880.0);
			MoonFill.RectLightComponent.SetLightColor(FLinearColor(0.46, 0.68, 1.0, 1.0));
			CodeMode::Reflection::SetPropertyText(MoonFill.RectLightComponent, "Temperature", "7800.0");
		}
		CoolWindowLightsSpawned += 1;
	}
}

FJsonObject Report;
Report.SetStringField("preset", "CozyInteriorFireplaceWarmth");
Report.SetNumberField("warmHearthLights", WarmLightsSpawned);
Report.SetNumberField("coolWindowFillLights", CoolWindowLightsSpawned);
Report.SetNumberField("hearthColorTempK", 2200.0);
Report.SetNumberField("moonFillColorTempK", 7800.0);

UE_LOGFMT(LogAngelscript, Log, "Configured cozy fireplace rig with {} warm hearth lights and {} cool moonlight window fills.", WarmLightsSpawned, CoolWindowLightsSpawned);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
