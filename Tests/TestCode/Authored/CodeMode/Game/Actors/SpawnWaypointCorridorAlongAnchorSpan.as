/**
 * @version v1
 * @summary Spawns an evenly spaced corridor of navigation waypoint target points between two tagged anchor actors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-waypoint-corridor-along-anchor-span
 */
/**
 * @begin spawn-waypoint-corridor-along-anchor-span
 * @summary Locates CorridorStart and CorridorEnd anchor actors and interpolates ATargetPoint waypoints between them.
 * @topic CodeMode
 */
TArray<AActor> StartAnchors;
TArray<AActor> EndAnchors;
GetAllActorsOfClassWithTag(FName("CorridorStart"), StartAnchors);
GetAllActorsOfClassWithTag(FName("CorridorEnd"), EndAnchors);

if (StartAnchors.Num() == 0 || EndAnchors.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "CorridorStart and CorridorEnd tagged actors are required to spawn a waypoint corridor.");
	FJsonObject MissingReport;
	MissingReport.SetBoolField("created", false);
	MissingReport.SetNumberField("startAnchorCount", StartAnchors.Num());
	MissingReport.SetNumberField("endAnchorCount", EndAnchors.Num());
	CodeMode::SetResultJson(MissingReport.SaveToString(false));
	return;
}

FVector StartPos = StartAnchors[0].GetActorLocation();
FVector EndPos = EndAnchors[0].GetActorLocation();
float64 TotalDistance = (StartPos).Distance(EndPos);
int32 SegmentCount = FMath::Clamp(int32(TotalDistance / 400.0), 2, 24);
FRotator CorridorHeading = (EndPos - StartPos).Rotation();

FJsonArray Waypoints;
for (int32 Step = 1; Step < SegmentCount; ++Step)
{
	float64 Alpha = float64(Step) / float64(SegmentCount);
	FVector WaypointPos = FMath::Lerp(StartPos, EndPos, Alpha);
	AActor Point = SpawnActor(ATargetPoint::StaticClass(), WaypointPos, CorridorHeading);
	if (Point == nullptr)
	{
		continue;
	}

	Point.Tags.Add(FName("GeneratedWaypoint"));
	Point.Tags.Add(FName(FString::Format("WaypointStep_{}", Step)));

	FJsonObject Entry;
	Entry.SetNumberField("step", Step);
	Entry.SetStringField("actor", Point.GetActorNameOrLabel());
	Entry.SetNumberField("x", WaypointPos.X);
	Entry.SetNumberField("y", WaypointPos.Y);
	Entry.SetNumberField("z", WaypointPos.Z);
	Waypoints.AddObject(Entry);
}

FJsonObject Report;
Report.SetBoolField("created", true);
Report.SetNumberField("totalDistanceCm", TotalDistance);
Report.SetNumberField("waypointCount", Waypoints.Num());
Report.SetArrayField("waypoints", Waypoints);

UE_LOGFMT(LogAngelscript, Log, "Spawned {} corridor waypoints spanning {} cm.", Waypoints.Num(), TotalDistance);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
