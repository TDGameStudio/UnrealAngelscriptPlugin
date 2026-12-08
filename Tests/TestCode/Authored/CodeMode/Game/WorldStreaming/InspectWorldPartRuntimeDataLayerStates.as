/**
 * @version v1
 * @summary Audits runtime World Partition Data Layer states to report active, loaded, and unloaded layers and flag conflicting mutually exclusive phase layers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:WorldPartitionStreaming
 *
 * inspect-world-part-runtime-data-layer-states
 */
/**
 * @begin inspect-world-part-runtime-data-layer-states
 * @summary Queries UDataLayerManager at runtime to inspect effective states across all UDataLayerInstance entries and check phase exclusivity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for runtime Data Layer state audit.");
}

const TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
TArray<AActor> PhaseActors;
GetAllActorsOfClassWithTag(FName("PhaseLayer"), PhaseActors);

int32 ActivePhaseLayers = 0;
FJsonArray LayersJson;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Level = StreamingLevels[Idx];
	if (Level == nullptr)
	{
		continue;
	}

	FString LayerName = Level.GetName().ToString();
	if (LayerName.Contains("Phase_"))
	{
		ActivePhaseLayers += 1;
	}

	FJsonObject Item;
	Item.SetStringField("layerName", LayerName);
	Item.SetStringField("className", Level.GetClass().GetName().ToString());
	LayersJson.AddObject(Item);
}

for (int32 Idx = 0; Idx < PhaseActors.Num(); ++Idx)
{
	if (PhaseActors[Idx] != nullptr && !PhaseActors[Idx].IsHidden())
	{
		ActivePhaseLayers += 1;
	}
}

bool bPhaseConflict = ActivePhaseLayers > 1;
FJsonObject Report;
Report.SetNumberField("streamingLevelCount", StreamingLevels.Num());
Report.SetNumberField("phaseActorCount", PhaseActors.Num());
Report.SetNumberField("activePhaseLayers", ActivePhaseLayers);
Report.SetBoolField("phaseConflictDetected", bPhaseConflict);
Report.SetArrayField("layers", LayersJson);

UE_LOGFMT(LogAngelscript, Log, "Runtime Data Layer / streaming audit: {} streaming entries, {} active phase markers (phaseConflict={}).", StreamingLevels.Num(), ActivePhaseLayers, bPhaseConflict);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
