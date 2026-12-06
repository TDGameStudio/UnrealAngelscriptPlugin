/**
 * @version v1
 * @summary Audits Stationary DirectionalLight cascaded shadow map settings for baked-to-dynamic shadow handoff quality.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-stationary-directional-light-cascade-distribution
 */
/**
 * @begin audit-stationary-directional-light-cascade-distribution
 * @summary Inspects DynamicShadowDistanceStationaryLight, cascade count, distribution exponent, and inset shadows on every stationary DirectionalLight.
 * @topic CodeMode
 */
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);

int32 StationaryDirCount = 0;
FJsonArray LightReports;

for (int32 Index = 0; Index < DirLights.Num(); ++Index)
{
	ADirectionalLight DirActor = DirLights[Index];
	if (DirActor == nullptr)
	{
		continue;
	}

	UDirectionalLightComponent Comp = Cast<UDirectionalLightComponent>(DirActor.LightComponent);
	if (Comp == nullptr || Comp.Mobility != EComponentMobility::Stationary)
	{
		continue;
	}

	StationaryDirCount += 1;
	float CsmDistance = Comp.DynamicShadowDistanceStationaryLight;
	int32 NumCascades = Comp.DynamicShadowCascades;
	float Exponent = Comp.CascadeDistributionExponent;
	float TransitionFraction = Comp.CascadeTransitionFraction;
	bool bUseInsetShadows = Comp.bUseInsetShadowsForMovableObjects;

	FJsonArray Warnings;
	if (CsmDistance <= 0.0f)
	{
		Warnings.AddString("DynamicShadowDistanceStationaryLight is zero; movable characters receive no CSM shadows.");
	}
	else if (CsmDistance > 20000.0f && NumCascades < 3)
	{
		Warnings.AddString("Large CSM distance with fewer than 3 cascades causes blocky close-range shadows.");
	}
	if (NumCascades > 4)
	{
		Warnings.AddString(f"DynamicShadowCascades ({NumCascades}) exceeds 4-cascade mobile/console budget.");
	}
	if (Exponent < 1.5f || Exponent > 4.0f)
	{
		Warnings.AddString(f"CascadeDistributionExponent ({Exponent}) outside balanced [1.5, 4.0] range.");
	}

	FJsonObject Entry;
	Entry.SetStringField("light", DirActor.GetActorNameOrLabel());
	Entry.SetNumberField("csmDistance", CsmDistance);
	Entry.SetNumberField("numCascades", NumCascades);
	Entry.SetNumberField("distributionExponent", Exponent);
	Entry.SetNumberField("transitionFraction", TransitionFraction);
	Entry.SetBoolField("useInsetShadows", bUseInsetShadows);
	Entry.SetArrayField("warnings", Warnings);
	LightReports.AddObject(Entry);
}

Log(f"Audited {StationaryDirCount} stationary DirectionalLight actors for CSM shadow handoff.");

FJsonObject Report;
Report.SetNumberField("stationaryDirectionalLightCount", StationaryDirCount);
Report.SetArrayField("lights", LightReports);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
