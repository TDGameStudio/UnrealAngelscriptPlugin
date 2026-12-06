/**
 * @version v1
 * @summary Audits DataLayer actor occupancy, reports empty layers, and removes actors from temporary scratch DataLayers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * remove-empty-or-orphaned-data-layer-assignments
 */
/**
 * @begin remove-empty-or-orphaned-data-layer-assignments
 * @summary Tallies loaded actors per UDataLayerInstance, flags layers with zero loaded actors, and detaches actors from temporary Temp_ prefix DataLayers.
 * @topic CodeMode
 */
UDataLayerEditorSubsystem DataLayerSub = UDataLayerEditorSubsystem::Get();
if (DataLayerSub == nullptr)
{
	Throw("UDataLayerEditorSubsystem is unavailable.");
}

TArray<UDataLayerInstance> AllLayers = DataLayerSub.GetAllDataLayers();
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TMap<FString, int32> LayerActorCounts;
for (int32 Index = 0; Index < AllLayers.Num(); ++Index)
{
	UDataLayerInstance Layer = AllLayers[Index];
	if (Layer != nullptr)
	{
		LayerActorCounts.Add(Layer.GetDataLayerShortName(), 0);
	}
}

int32 DetachedFromTempCount = 0;
for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<const UDataLayerInstance> ActorLayers = Actor.GetDataLayerInstances();
	for (int32 LayerIdx = 0; LayerIdx < ActorLayers.Num(); ++LayerIdx)
	{
		const UDataLayerInstance Layer = ActorLayers[LayerIdx];
		if (Layer == nullptr)
		{
			continue;
		}

		FString Name = Layer.GetDataLayerShortName();
		int32 Count = 0;
		LayerActorCounts.Find(Name, Count);
		LayerActorCounts.Add(Name, Count + 1);
	}
}

FJsonArray EmptyLayers;
FJsonArray CleanedTempLayers;
for (int32 Index = 0; Index < AllLayers.Num(); ++Index)
{
	UDataLayerInstance Layer = AllLayers[Index];
	if (Layer == nullptr)
	{
		continue;
	}

	FString Name = Layer.GetDataLayerShortName();
	int32 Count = 0;
	LayerActorCounts.Find(Name, Count);

	if (Count == 0)
	{
		EmptyLayers.AddString(Name);
	}
	else if (Name.StartsWith("Temp_"))
	{
		TArray<AActor> TempMembers;
		for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
		{
			AActor Actor = AllActors[ActorIdx];
			if (Actor != nullptr && Actor.ContainsDataLayer(Layer))
			{
				Actor.Modify();
				TempMembers.Add(Actor);
			}
		}

		if (TempMembers.Num() > 0)
		{
			DataLayerSub.RemoveActorsFromDataLayer(TempMembers, Layer);
			DetachedFromTempCount += TempMembers.Num();
			CleanedTempLayers.AddString(Name);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalLayers", AllLayers.Num());
Report.SetNumberField("emptyLayerCount", EmptyLayers.Num());
Report.SetNumberField("detachedFromTempCount", DetachedFromTempCount);
Report.SetArrayField("emptyLayers", EmptyLayers);
Report.SetArrayField("cleanedTempLayers", CleanedTempLayers);

Log(f"Found {EmptyLayers.Num()} empty DataLayers and detached {DetachedFromTempCount} actors from {CleanedTempLayers.Num()} temporary DataLayers.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
