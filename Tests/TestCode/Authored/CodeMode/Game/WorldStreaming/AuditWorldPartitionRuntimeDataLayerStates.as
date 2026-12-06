/**
 * @version v1
 * @summary Audits runtime World Partition Data Layer states to report active, loaded, and unloaded layers and flag conflicting mutually exclusive phase layers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:WorldPartitionStreaming
 *
 * audit-world-partition-runtime-data-layer-states
 */
/**
 * @begin audit-world-partition-runtime-data-layer-states
 * @summary Queries UDataLayerManager at runtime to inspect effective states across all UDataLayerInstance entries and check phase exclusivity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for runtime Data Layer state audit.");
}

UDataLayerManager DataLayerMgr = UDataLayerManager::GetDataLayerManager(World);
if (DataLayerMgr == nullptr)
{
	FJsonObject EmptyReport;
	EmptyReport.SetBoolField("hasDataLayerManager", false);
	EmptyReport.SetNumberField("dataLayerCount", 0);
	Log("Runtime Data Layer audit: world has no active UDataLayerManager (non-World-Partition map).");
	CodeMode::SetResultJson(EmptyReport.SaveToString(false));
}
else
{
	TArray<UDataLayerInstance> Instances = DataLayerMgr.GetDataLayerInstances();
	int32 ActivatedCount = 0;
	int32 LoadedCount = 0;
	int32 UnloadedCount = 0;
	int32 ActivePhaseLayers = 0;
	FJsonArray LayersJson;

	for (int32 Idx = 0; Idx < Instances.Num(); ++Idx)
	{
		UDataLayerInstance Layer = Instances[Idx];
		if (Layer == nullptr)
		{
			continue;
		}

		EDataLayerRuntimeState State = DataLayerMgr.GetDataLayerInstanceEffectiveRuntimeState(Layer);
		FString LayerName = f"{Layer.GetDataLayerFullName()}";
		FString StateName = "Unloaded";

		if (State == EDataLayerRuntimeState::Activated)
		{
			ActivatedCount += 1;
			StateName = "Activated";
			if (LayerName.Contains("Phase_"))
			{
				ActivePhaseLayers += 1;
			}
		}
		else if (State == EDataLayerRuntimeState::Loaded)
		{
			LoadedCount += 1;
			StateName = "Loaded";
		}
		else
		{
			UnloadedCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("layerName", LayerName);
		Item.SetStringField("effectiveState", StateName);
		LayersJson.AddObject(Item);
	}

	bool bPhaseConflict = ActivePhaseLayers > 1;
	FJsonObject Report;
	Report.SetBoolField("hasDataLayerManager", true);
	Report.SetNumberField("dataLayerCount", Instances.Num());
	Report.SetNumberField("activatedCount", ActivatedCount);
	Report.SetNumberField("loadedCount", LoadedCount);
	Report.SetNumberField("unloadedCount", UnloadedCount);
	Report.SetNumberField("activePhaseLayers", ActivePhaseLayers);
	Report.SetBoolField("phaseConflictDetected", bPhaseConflict);
	Report.SetArrayField("layers", LayersJson);

	Log(f"Runtime Data Layer audit: {ActivatedCount} activated, {LoadedCount} loaded, {UnloadedCount} unloaded (phaseConflict={bPhaseConflict}).");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
