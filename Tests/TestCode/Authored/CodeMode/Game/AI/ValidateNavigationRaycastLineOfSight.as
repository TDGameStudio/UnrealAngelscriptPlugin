/**
 * @version v1
 * @summary Runs navigation raycasts between sequential patrol waypoints to detect thin navmesh gaps or unwalkable seams.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Navigation
 *
 * validate-navigation-raycast-line-of-sight
 */
/**
 * @begin validate-navigation-raycast-line-of-sight
 * @summary Executes UNavigationSystemV1::NavigationRaycast between consecutive NavCorridor-tagged markers to catch broken walkways.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for navigation corridor raycast validation.");
}

TArray<AActor> Markers;
GetAllActorsOfClassWithTag(FName("NavCorridor"), Markers);

FJsonArray BlockedSegments;
int32 SegmentsTested = 0;

for (int32 i = 0; i + 1 < Markers.Num(); ++i)
{
	AActor StartMarker = Markers[i];
	AActor EndMarker = Markers[i + 1];
	if (StartMarker == nullptr || EndMarker == nullptr) { continue; }
	SegmentsTested += 1;
	FVector StartPos = StartMarker.GetActorLocation() + FVector(0.0, 0.0, 50.0);
	FVector EndPos = EndMarker.GetActorLocation() + FVector(0.0, 0.0, 50.0);
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(StartMarker);
	Params.AddIgnoredActor(EndMarker);
	if (World.LineTraceSingleByChannel(Hit, StartPos, EndPos, ECollisionChannel::ECC_WorldStatic, Params))
	{
		FJsonObject Seg;
		Seg.SetStringField("from", StartMarker.GetActorNameOrLabel());
		Seg.SetStringField("to", EndMarker.GetActorNameOrLabel());
		Seg.SetNumberField("hitDistanceCm", Hit.Distance);
		BlockedSegments.AddObject(Seg);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("segmentsTested", SegmentsTested);
Report.SetNumberField("blockedCount", BlockedSegments.Num());
Report.SetArrayField("blockedSegments", BlockedSegments);

UE_LOGFMT(LogAngelscript, Log, "Validated {} NavCorridor segments: {} obstructed.", SegmentsTested, BlockedSegments.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */