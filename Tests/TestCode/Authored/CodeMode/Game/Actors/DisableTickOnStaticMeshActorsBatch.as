/**
 * @version v1
 * @summary Disables unnecessary actor and component ticking on static AStaticMeshActors that do not require per-frame updates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * disable-tick-on-static-mesh-actors-batch
 */
/**
 * @begin disable-tick-on-static-mesh-actors-batch
 * @summary Finds Static-mobility AStaticMeshActor instances without KeepTickEnabled tags and disables actor and component ticking cleanly.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

int32 ActorsDisabled = 0;
int32 ComponentsDisabled = 0;
FJsonArray UpdatedActors;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr || MeshActor.ActorHasTag(FName("KeepTickEnabled")))
	{
		continue;
	}

	USceneComponent Root = MeshActor.GetRootComponent();
	if (Root == nullptr || Root.Mobility != EComponentMobility::Static)
	{
		continue;
	}

	bool bActorChanged = false;
	if (MeshActor.IsActorTickEnabled())
	{
		MeshActor.Modify();
		MeshActor.SetActorTickInterval(60.0f);
		ActorsDisabled += 1;
		bActorChanged = true;
	}

	int32 LocalCompDisabled = 0;
	TArray<UActorComponent> Comps;
	MeshActor.GetComponentsByClass(Comps);
	for (int32 CompIndex = 0; CompIndex < Comps.Num(); ++CompIndex)
	{
		UActorComponent Comp = Comps[CompIndex];
		if (Comp != nullptr && Comp.IsComponentTickEnabled())
		{
			Comp.SetComponentTickEnabled(false);
			ComponentsDisabled += 1;
			LocalCompDisabled += 1;
		}
	}

	if (bActorChanged || LocalCompDisabled > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", MeshActor.GetActorNameOrLabel());
		Item.SetBoolField("actorTickDisabled", bActorChanged);
		Item.SetNumberField("componentsTickDisabled", LocalCompDisabled);
		UpdatedActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedStaticMeshActors", MeshActors.Num());
Report.SetNumberField("actorsDisabled", ActorsDisabled);
Report.SetNumberField("componentsDisabled", ComponentsDisabled);
Report.SetArrayField("updatedActors", UpdatedActors);

UE_LOGFMT(LogAngelscript, Log, "Disabled unnecessary tick on {} static mesh actors and {} components.", ActorsDisabled, ComponentsDisabled);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
