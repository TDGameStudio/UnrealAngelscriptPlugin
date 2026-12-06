/**
 * @version v1
 * @summary Audits SkyAtmosphere Rayleigh, Mie, multi-scattering, and planetary radius parameters for physical plausibility.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-sky-atmosphere-rayleigh-mie-and-ground-albedo
 */
/**
 * @begin audit-sky-atmosphere-rayleigh-mie-and-ground-albedo
 * @summary Inspects every ASkyAtmosphere component for extreme Mie anisotropy, unrealistic planet radius, or disabled multi-scattering.
 * @topic CodeMode
 */
TArray<ASkyAtmosphere> Atmospheres;
GetAllActorsOfClass(Atmospheres);

FJsonArray AtmoReports;
int32 IssueCount = 0;

for (int32 Index = 0; Index < Atmospheres.Num(); ++Index)
{
	ASkyAtmosphere AtmoActor = Atmospheres[Index];
	if (AtmoActor == nullptr)
	{
		continue;
	}

	USkyAtmosphereComponent Comp = AtmoActor.GetComponent();
	if (Comp == nullptr)
	{
		continue;
	}

	float BottomRadiusKm = Comp.BottomRadius;
	float AtmoHeightKm = Comp.AtmosphereHeight;
	float MultiScattering = Comp.MultiScatteringFactor;
	float RayleighScale = Comp.RayleighScatteringScale;
	float MieScale = Comp.MieScatteringScale;
	float MieAnisotropy = Comp.MieAnisotropy;

	FJsonArray Warnings;
	if (BottomRadiusKm < 100.0f)
	{
		Warnings.AddString(f"BottomRadius ({BottomRadiusKm} km) produces extreme horizon curvature.");
	}
	if (AtmoHeightKm < 10.0f || AtmoHeightKm > 200.0f)
	{
		Warnings.AddString(f"AtmosphereHeight ({AtmoHeightKm} km) outside standard [10, 200] km envelope.");
	}
	if (MieAnisotropy >= 0.99f || MieAnisotropy < 0.0f)
	{
		Warnings.AddString(f"MieAnisotropy ({MieAnisotropy}) risks sun-disc halo artifacts.");
	}
	if (MultiScattering <= 0.0f)
	{
		Warnings.AddString("MultiScatteringFactor is zero; shadowed sky hemisphere will look unnaturally dark.");
	}

	IssueCount += Warnings.Num();
	FJsonObject Entry;
	Entry.SetStringField("actor", AtmoActor.GetActorNameOrLabel());
	Entry.SetNumberField("bottomRadiusKm", BottomRadiusKm);
	Entry.SetNumberField("atmosphereHeightKm", AtmoHeightKm);
	Entry.SetNumberField("multiScatteringFactor", MultiScattering);
	Entry.SetNumberField("rayleighScatteringScale", RayleighScale);
	Entry.SetNumberField("mieScatteringScale", MieScale);
	Entry.SetNumberField("mieAnisotropy", MieAnisotropy);
	Entry.SetArrayField("warnings", Warnings);
	AtmoReports.AddObject(Entry);
}

Log(f"Audited {Atmospheres.Num()} SkyAtmosphere actors with {IssueCount} parameter warnings.");

FJsonObject Report;
Report.SetNumberField("skyAtmosphereCount", Atmospheres.Num());
Report.SetNumberField("totalWarnings", IssueCount);
Report.SetArrayField("atmospheres", AtmoReports);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
