/**
 * @version v1
 * @summary Verifies vertical vehicle clearance above tagged road markers using downward line traces and landscape height comparisons.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-landscape-road-clearance-traces
 */
/**
 * @begin check-landscape-road-clearance-traces
 * @summary Runs vertical UWorld::LineTraceSingleByChannel checks above RoadWayPoint actors to flag overhanging geometry below 450cm vehicle clearance or terrain poking above road level.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for road clearance audit.");
}

TArray<AActor> RoadMarkers;
GetAllActorsOfClassWithTag(FName("RoadWayPoint"), RoadMarkers);

TArray<ALandscapeProxy> Landscapes;
GetAllActorsOfClass(Landscapes);

const float64 RequiredClearanceCm = 450.0;
const float64 TerrainPokeToleranceCm = 8.0;
FJsonArray ClearanceViolations;
FJsonArray TerrainPokeViolations;

for (int32 Index = 0; Index < RoadMarkers.Num(); ++Index)
{
	AActor Marker = RoadMarkers[Index];
	if (Marker == nullptr)
	{
		continue;
	}

	FVector RoadLoc = Marker.GetActorLocation();
	FVector TraceStart = RoadLoc + FVector(0.0, 0.0, 20.0);
	FVector TraceEnd = RoadLoc + FVector(0.0, 0.0, RequiredClearanceCm);

	FHitResult OverheadHit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Marker);

	if (World.LineTraceSingleByChannel(OverheadHit, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility, Params))
	{
		float64 ClearanceCm = OverheadHit.ImpactPoint.Z - RoadLoc.Z;
		FJsonObject Issue;
		Issue.SetStringField("markerLabel", Marker.GetActorNameOrLabel());
		Issue.SetNumberField("clearanceCm", ClearanceCm);
		Issue.SetStringField("blockingActor", OverheadHit.GetActor() != nullptr ? OverheadHit.GetActor().GetActorNameOrLabel() : "Unknown");
		ClearanceViolations.AddObject(Issue);
	}

	FHitResult TerrainHit;
	FVector TerrainTraceStart = RoadLoc + FVector(0.0, 0.0, 500.0);
	FVector TerrainTraceEnd = RoadLoc - FVector(0.0, 0.0, 500.0);
	if (World.LineTraceSingleByChannel(TerrainHit, TerrainTraceStart, TerrainTraceEnd, ECollisionChannel::ECC_Visibility, Params))
	{
		float64 PokeHeight = TerrainHit.ImpactPoint.Z - RoadLoc.Z;
		if (PokeHeight > TerrainPokeToleranceCm)
		{
			FJsonObject Poke;
			Poke.SetStringField("markerLabel", Marker.GetActorNameOrLabel());
			Poke.SetNumberField("terrainAboveRoadCm", PokeHeight);
			TerrainPokeViolations.AddObject(Poke);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("roadMarkerCount", RoadMarkers.Num());
Report.SetNumberField("requiredClearanceCm", RequiredClearanceCm);
Report.SetNumberField("overheadClearanceViolations", ClearanceViolations.Num());
Report.SetNumberField("terrainPokeViolations", TerrainPokeViolations.Num());
Report.SetArrayField("clearanceViolations", ClearanceViolations);
Report.SetArrayField("terrainPokeViolations", TerrainPokeViolations);

UE_LOGFMT(LogAngelscript, Log, "Checked {} road markers: {} overhead clearance issues, {} terrain poke-throughs.", RoadMarkers.Num(), ClearanceViolations.Num(), TerrainPokeViolations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
