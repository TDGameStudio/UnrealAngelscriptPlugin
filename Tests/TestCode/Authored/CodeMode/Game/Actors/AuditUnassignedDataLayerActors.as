/**
 * @version v1
 * @summary Audits World Partition level actors for missing or multi-layered Data Layer assignments using the DataLayerEditorSubsystem.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-unassigned-data-layer-actors
 */
/**
 * @begin audit-unassigned-data-layer-actors
 * @summary Queries actor Data Layer membership across the current level to flag unassigned actors and actors belonging to multiple layers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for Data Layer assignment audit.");
}

UDataLayerEditorSubsystem DataLayerSubsystem = UDataLayerEditorSubsystem::Get();
if (DataLayerSubsystem == nullptr)
{
	Throw("UDataLayerEditorSubsystem is unavailable in the current session.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 UnassignedCount = 0;
int32 SingleLayerCount = 0;
int32 MultiLayerCount = 0;
FJsonArray MultiLayerActors;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || Cast<AWorldSettings>(Actor) != nullptr)
	{
		continue;
	}

	TArray<const UDataLayerInstance> Layers = Actor.GetDataLayerInstances();
	if (Layers.Num() == 0)
	{
		UnassignedCount += 1;
	}
	else if (Layers.Num() == 1)
	{
		SingleLayerCount += 1;
	}
	else
	{
		MultiLayerCount += 1;
		FJsonArray LayerNames;
		for (int32 LayerIdx = 0; LayerIdx < Layers.Num(); ++LayerIdx)
		{
			if (Layers[LayerIdx] != nullptr)
			{
				LayerNames.AddString(Layers[LayerIdx].GetDataLayerShortName());
			}
		}

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("layerCount", Layers.Num());
		Entry.SetArrayField("layers", LayerNames);
		MultiLayerActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("unassignedActors", UnassignedCount);
Report.SetNumberField("singleLayerActors", SingleLayerCount);
Report.SetNumberField("multiLayerActors", MultiLayerCount);
Report.SetArrayField("multiLayerDetails", MultiLayerActors);

Log(f"Data Layer audit: {UnassignedCount} unassigned, {SingleLayerCount} single-layer, {MultiLayerCount} multi-layer actors.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
