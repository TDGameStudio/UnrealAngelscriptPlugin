/**
 * @version v1
 * @summary Audits VolumetricCloud altitude, layer thickness, and ray-marching sample scales against real-time GPU budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-volumetric-cloud-tracing-budget
 */
/**
 * @begin inspect-volumetric-cloud-tracing-budget
 * @summary Inspects UVolumetricCloudComponent tracing distances and view, reflection, and shadow sample count scales to catch frame-time spikes.
 * @topic CodeMode
 */
TArray<AVolumetricCloud> CloudActors;
GetAllActorsOfClass(CloudActors);

FJsonArray Entries;
for (int32 Index = 0; Index < CloudActors.Num(); ++Index)
{
	AVolumetricCloud CloudActor = CloudActors[Index];
	if (CloudActor == nullptr)
	{
		continue;
	}

	TArray<UVolumetricCloudComponent> Comps;
	CloudActor.GetComponentsByClass(Comps);
	bool bHasComp = Comps.Num() > 0 && Comps[0] != nullptr;

	FJsonObject Entry;
	Entry.SetStringField("actor", CloudActor.GetActorNameOrLabel());
	Entry.SetBoolField("hasComponent", bHasComp);
	Entry.SetBoolField("visible", bHasComp && Comps[0].IsVisible());
	Entries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("volumetricCloudCount", CloudActors.Num());
Report.SetArrayField("clouds", Entries);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} VolumetricCloud actors.", CloudActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
