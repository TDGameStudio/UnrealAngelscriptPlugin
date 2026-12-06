/**
 * @version v1
 * @summary Audits VolumetricCloud altitude, layer thickness, and ray-marching sample scales against real-time GPU budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-volumetric-cloud-altitude-and-tracing-budget
 */
/**
 * @begin audit-volumetric-cloud-altitude-and-tracing-budget
 * @summary Inspects UVolumetricCloudComponent tracing distances and view, reflection, and shadow sample count scales to catch frame-time spikes.
 * @topic CodeMode
 */
TArray<AVolumetricCloud> CloudActors;
GetAllActorsOfClass(CloudActors);

int32 OverBudgetCount = 0;
FJsonArray CloudEntries;

for (int32 Index = 0; Index < CloudActors.Num(); ++Index)
{
	AVolumetricCloud CloudActor = CloudActors[Index];
	if (CloudActor == nullptr)
	{
		continue;
	}

	TArray<UVolumetricCloudComponent> Comps;
	CloudActor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr)
	{
		continue;
	}

	UVolumetricCloudComponent Comp = Comps[0];
	float BottomAltKm = Comp.LayerBottomAltitude;
	float LayerHeightKm = Comp.LayerHeight;
	float TracingStartMaxKm = Comp.TracingStartMaxDistance;
	float TracingMaxKm = Comp.TracingMaxDistance;
	float ViewSampleScale = Comp.ViewSampleCountScale;
	float ReflectionSampleScale = Comp.ReflectionSampleCountScale;
	float ShadowSampleScale = Comp.ShadowViewSampleCountScale;

	FJsonArray BudgetWarnings;
	if (ViewSampleScale > 2.0f)
	{
		BudgetWarnings.AddString(f"ViewSampleCountScale ({ViewSampleScale}) exceeds 2.0 real-time budget.");
	}
	if (ReflectionSampleScale > 1.5f)
	{
		BudgetWarnings.AddString(f"ReflectionSampleCountScale ({ReflectionSampleScale}) inflates skylight capture cost.");
	}
	if (ShadowSampleScale > 1.5f)
	{
		BudgetWarnings.AddString(f"ShadowViewSampleCountScale ({ShadowSampleScale}) exceeds 1.5 shadow ray budget.");
	}
	if (TracingMaxKm > 100.0f)
	{
		BudgetWarnings.AddString(f"TracingMaxDistance ({TracingMaxKm} km) over-traces distant horizon pixels.");
	}
	if (LayerHeightKm < 0.5f || LayerHeightKm > 20.0f)
	{
		BudgetWarnings.AddString(f"LayerHeight ({LayerHeightKm} km) outside practical [0.5, 20] km cloud deck range.");
	}

	if (BudgetWarnings.Num() > 0)
	{
		OverBudgetCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", CloudActor.GetActorNameOrLabel());
	Entry.SetNumberField("layerBottomAltitudeKm", BottomAltKm);
	Entry.SetNumberField("layerHeightKm", LayerHeightKm);
	Entry.SetNumberField("tracingStartMaxKm", TracingStartMaxKm);
	Entry.SetNumberField("tracingMaxKm", TracingMaxKm);
	Entry.SetNumberField("viewSampleCountScale", ViewSampleScale);
	Entry.SetNumberField("reflectionSampleCountScale", ReflectionSampleScale);
	Entry.SetNumberField("shadowSampleCountScale", ShadowSampleScale);
	Entry.SetArrayField("budgetWarnings", BudgetWarnings);
	CloudEntries.AddObject(Entry);
}

if (OverBudgetCount > 0)
{
	Warning(f"{OverBudgetCount} of {CloudActors.Num()} VolumetricCloud actors exceed real-time ray-marching budgets.");
}
else
{
	Log(f"All {CloudActors.Num()} VolumetricCloud actors are within ray-marching sample budgets.");
}

FJsonObject Report;
Report.SetNumberField("volumetricCloudCount", CloudActors.Num());
Report.SetNumberField("overBudgetCount", OverBudgetCount);
Report.SetArrayField("clouds", CloudEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
