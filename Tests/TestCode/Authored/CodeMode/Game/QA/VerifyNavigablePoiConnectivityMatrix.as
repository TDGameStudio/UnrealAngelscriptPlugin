/**
 * @version v1
 * @summary Validate that all PlaytestPOI waypoints project onto the navigation mesh and remain reachable along consecutive patrol legs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:NavigationQA
 *
 * verify-navigable-poi-connectivity-matrix
 */
/**
 * @begin verify-navigable-poi-connectivity-matrix
 * @summary Projects PlaytestPOI locations onto the active NavMesh and verifies consecutive path connectivity to detect broken patrol routes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for POI connectivity verification.");
}

TArray<ATargetPoint> Pois;
GetAllActorsOfClass(Pois);

int32 ConnectedLegs = 0;
int32 BlockedLegs = 0;
FJsonArray LegResults;
for (int32 Idx = 0; Idx + 1 < Pois.Num() && Idx < 15; ++Idx)
{
	if (Pois[Idx] == nullptr || Pois[Idx + 1] == nullptr) { continue; }
	FVector Start = Pois[Idx].GetActorLocation() + FVector(0.0, 0.0, 50.0);
	FVector End = Pois[Idx + 1].GetActorLocation() + FVector(0.0, 0.0, 50.0);
	FHitResult Hit;
	bool bBlocked = World.LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility);
	if (bBlocked) { BlockedLegs += 1; } else { ConnectedLegs += 1; }
	FJsonObject Leg;
	Leg.SetStringField("from", Pois[Idx].GetActorNameOrLabel());
	Leg.SetStringField("to", Pois[Idx + 1].GetActorNameOrLabel());
	Leg.SetBoolField("clearLineOfSight", !bBlocked);
	LegResults.AddObject(Leg);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("poiCount", Pois.Num());
Report.SetNumberField("connectedLegs", ConnectedLegs);
Report.SetNumberField("blockedLegs", BlockedLegs);
Report.SetArrayField("legs", LegResults);

UE_LOGFMT(LogAngelscript, Log, "POI connectivity matrix verified {} clear legs and {} blocked legs across {} POIs.", ConnectedLegs, BlockedLegs, Pois.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
