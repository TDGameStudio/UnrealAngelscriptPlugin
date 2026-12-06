/**
 * @version v1
 * @summary Audits WaterBody and WaterZone World Partition spatial loading flags and HLOD layer assignments.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:WorldPartitionStreaming
 * @topic Cap:WaterSystem
 *
 * check-water-body-hlod-streaming-grid
 */
/**
 * @begin check-water-body-hlod-streaming-grid
 * @summary Checks bIsSpatiallyLoaded, RuntimeGrid, and HLODLayer on WaterBodies and WaterZones to prevent distant oceans or lakes from streaming out prematurely.
 * @topic CodeMode
 */
TArray<AWaterBody> WaterBodies;
WaterSystem::GetAllWaterBodies(WaterBodies);

TArray<AWaterZone> WaterZones;
WaterSystem::GetAllWaterZones(WaterZones);

int32 SpatiallyLoadedOceans = 0;
int32 MissingHLODWaterBodies = 0;
int32 SpatiallyLoadedZones = 0;
FJsonArray StreamingWarnings;

for (int32 Index = 0; Index < WaterBodies.Num(); ++Index)
{
	AWaterBody Body = WaterBodies[Index];
	if (Body == nullptr)
	{
		continue;
	}

	bool bSpatiallyLoaded = WorldPartitionAudit::IsActorSpatiallyLoaded(Body);
	FString RuntimeGrid = WorldPartitionAudit::GetActorRuntimeGrid(Body);
	FString HLODLayer = WorldPartitionAudit::GetActorHLODLayerName(Body);
	FString BodyType = WaterSystem::GetWaterBodyTypeName(Body);

	if (BodyType == "Ocean" && bSpatiallyLoaded)
	{
		SpatiallyLoadedOceans += 1;
		StreamingWarnings.AddString(f"Ocean '{Body.GetActorNameOrLabel()}' is spatially loaded on grid '{RuntimeGrid}'; should remain always loaded.");
	}
	if (bSpatiallyLoaded && HLODLayer.IsEmpty())
	{
		MissingHLODWaterBodies += 1;
		StreamingWarnings.AddString(f"Spatially loaded WaterBody '{Body.GetActorNameOrLabel()}' has no HLODLayer assigned.");
	}
}

for (int32 ZoneIdx = 0; ZoneIdx < WaterZones.Num(); ++ZoneIdx)
{
	AWaterZone Zone = WaterZones[ZoneIdx];
	if (Zone == nullptr)
	{
		continue;
	}
	if (WorldPartitionAudit::IsActorSpatiallyLoaded(Zone))
	{
		SpatiallyLoadedZones += 1;
		StreamingWarnings.AddString(f"WaterZone '{Zone.GetActorNameOrLabel()}' is spatially loaded; unload can drop WaterInfoTexture for overlapping rivers.");
	}
}

Log(f"Water streaming audit: {SpatiallyLoadedOceans} spatial oceans, {MissingHLODWaterBodies} missing HLODs, {SpatiallyLoadedZones} spatial WaterZones.");

FJsonObject Report;
Report.SetNumberField("waterBodyCount", WaterBodies.Num());
Report.SetNumberField("waterZoneCount", WaterZones.Num());
Report.SetNumberField("spatiallyLoadedOceans", SpatiallyLoadedOceans);
Report.SetNumberField("missingHLODWaterBodies", MissingHLODWaterBodies);
Report.SetNumberField("spatiallyLoadedZones", SpatiallyLoadedZones);
Report.SetArrayField("streamingWarnings", StreamingWarnings);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
