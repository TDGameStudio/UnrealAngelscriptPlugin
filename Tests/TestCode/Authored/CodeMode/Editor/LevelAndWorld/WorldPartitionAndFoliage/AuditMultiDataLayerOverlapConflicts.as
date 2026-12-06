/**
 * @version v1
 * @summary Detects actors assigned to mutually exclusive DataLayers such as conflicting day/night lighting or multiple quest phases.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-multi-data-layer-overlap-conflicts
 */
/**
 * @begin audit-multi-data-layer-overlap-conflicts
 * @summary Scans all loaded actors' DataLayer instances to flag actors simultaneously belonging to Day and Night layers or multiple QuestPhase layers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for DataLayer conflict audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray Conflicts;
int32 MultiLayerActors = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<const UDataLayerInstance> Layers = Actor.GetDataLayerInstances();
	if (Layers.Num() < 2)
	{
		continue;
	}

	MultiLayerActors += 1;
	bool bHasDay = false;
	bool bHasNight = false;
	int32 QuestPhaseCount = 0;
	FJsonArray LayerNames;

	for (int32 LayerIdx = 0; LayerIdx < Layers.Num(); ++LayerIdx)
	{
		const UDataLayerInstance Layer = Layers[LayerIdx];
		if (Layer == nullptr)
		{
			continue;
		}

		FString Name = Layer.GetDataLayerShortName();
		LayerNames.AddString(Name);

		if (Name.Contains("Day_"))
		{
			bHasDay = true;
		}
		if (Name.Contains("Night_"))
		{
			bHasNight = true;
		}
		if (Name.StartsWith("QuestPhase_"))
		{
			QuestPhaseCount += 1;
		}
	}

	bool bDayNightConflict = bHasDay && bHasNight;
	bool bQuestConflict = QuestPhaseCount > 1;
	if (bDayNightConflict || bQuestConflict)
	{
		FJsonObject Conflict;
		Conflict.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Conflict.SetBoolField("dayNightConflict", bDayNightConflict);
		Conflict.SetBoolField("multiQuestPhaseConflict", bQuestConflict);
		Conflict.SetArrayField("assignedLayers", LayerNames);
		Conflicts.AddObject(Conflict);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("inspectedActors", AllActors.Num());
Report.SetNumberField("multiLayerActors", MultiLayerActors);
Report.SetNumberField("conflictCount", Conflicts.Num());
Report.SetArrayField("conflicts", Conflicts);

if (Conflicts.Num() > 0)
{
	Warning(f"Detected {Conflicts.Num()} actors with mutually exclusive DataLayer assignments.");
}
else
{
	Log(f"Audited {MultiLayerActors} multi-layer actors with zero exclusivity conflicts.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
