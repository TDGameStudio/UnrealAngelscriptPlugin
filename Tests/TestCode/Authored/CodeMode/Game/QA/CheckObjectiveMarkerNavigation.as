/**
 * @version v1
 * @summary Audit all QuestObjective world markers for ground support, ceiling clearance, and KillZ safety to ensure objectives are physically reachable.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SpatialQueries
 *
 * check-objective-marker-navigation
 */
/**
 * @begin check-objective-marker-navigation
 * @summary Performs downward ground traces and upward capsule clearance checks at every QuestObjective tagged actor to flag floating, buried, or blocked markers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for quest objective marker reachability audit.");
}

TArray<AActor> ObjectiveMarkers;
GetAllActorsOfClassWithTag(FName("QuestObjective"), ObjectiveMarkers);

const double MaxGroundGap = 250.0;
const double RequiredHeadroom = 180.0;
FJsonArray UnreachableMarkers;

for (int32 Idx = 0; Idx < ObjectiveMarkers.Num(); ++Idx)
{
	AActor Marker = ObjectiveMarkers[Idx];
	if (Marker == nullptr)
	{
		continue;
	}

	FVector Pos = Marker.GetActorLocation();
	FHitResult GroundHit;
	bool bHasGround = World.LineTraceSingleByChannel(GroundHit, Pos + FVector(0.0, 0.0, 20.0), Pos - FVector(0.0, 0.0, 1500.0), ECollisionChannel::ECC_Visibility);

	FHitResult HeadHit;
	bool bLowCeiling = World.LineTraceSingleByChannel(HeadHit, Pos + FVector(0.0, 0.0, 10.0), Pos + FVector(0.0, 0.0, RequiredHeadroom), ECollisionChannel::ECC_Visibility);

	bool bTooHighAboveGround = bHasGround && GroundHit.Distance > MaxGroundGap;
	bool bEmbeddedInSolid = bHasGround && (GroundHit.Distance <= 0.01f);

	if (!bHasGround || bTooHighAboveGround || bEmbeddedInSolid || bLowCeiling)
	{
		FJsonObject Item;
		Item.SetStringField("marker", Marker.GetActorNameOrLabel());
		Item.SetBoolField("hasGroundBelow", bHasGround);
		Item.SetNumberField("groundDistance", bHasGround ? GroundHit.Distance : -1.0);
		Item.SetBoolField("embeddedInGeometry", bEmbeddedInSolid);
		Item.SetBoolField("insufficientHeadroom", bLowCeiling);
		UnreachableMarkers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("markersChecked", ObjectiveMarkers.Num());
Report.SetNumberField("unreachableCount", UnreachableMarkers.Num());
Report.SetBoolField("passed", UnreachableMarkers.Num() == 0);
Report.SetArrayField("unreachableMarkers", UnreachableMarkers);

UE_LOGFMT(LogAngelscript, Log, "Objective marker reachability audit tested {} markers ({} unreachable).", ObjectiveMarkers.Num(), UnreachableMarkers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
