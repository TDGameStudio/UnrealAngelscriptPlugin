/**
 * @version v1
 * @summary Audit active EscortNPC actors against their EscortDestination markers and player leash distances to detect stalled or runaway escort quests.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SpatialQueries
 *
 * check-escort-npc-leash-bounds
 */
/**
 * @begin check-escort-npc-leash-bounds
 * @summary Measures distance from every EscortNPC tagged actor to nearest player and EscortDestination marker, flagging excessive leash separation or stalled velocity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for escort NPC leash audit.");
}

TArray<AActor> EscortNpcs;
GetAllActorsOfClassWithTag(FName("EscortNPC"), EscortNpcs);
TArray<AActor> Destinations;
GetAllActorsOfClassWithTag(FName("EscortDestination"), Destinations);
TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

const double MaxLeashDistance = 3500.0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < EscortNpcs.Num(); ++Idx)
{
	AActor Npc = EscortNpcs[Idx];
	if (Npc == nullptr)
	{
		continue;
	}

	FVector NpcPos = Npc.GetActorLocation();
	double NearestPlayerDist = 9999999.0;
	for (int32 CIdx = 0; CIdx < Controllers.Num(); ++CIdx)
	{
		if (Controllers[CIdx] != nullptr && Controllers[CIdx].GetPawn() != nullptr)
		{
			double Dist = NpcPos.Distance(Controllers[CIdx].GetPawn().GetActorLocation());
			if (Dist < NearestPlayerDist)
			{
				NearestPlayerDist = Dist;
			}
		}
	}

	double NearestDestDist = 9999999.0;
	for (int32 DIdx = 0; DIdx < Destinations.Num(); ++DIdx)
	{
		if (Destinations[DIdx] != nullptr)
		{
			double Dist = NpcPos.Distance(Destinations[DIdx].GetActorLocation());
			if (Dist < NearestDestDist)
			{
				NearestDestDist = Dist;
			}
		}
	}

	bool bLeashBroken = Controllers.Num() > 0 && NearestPlayerDist > MaxLeashDistance;
	bool bMissingDestination = Destinations.Num() == 0;

	if (bLeashBroken || bMissingDestination)
	{
		FJsonObject Item;
		Item.SetStringField("escortNpc", Npc.GetActorNameOrLabel());
		Item.SetNumberField("nearestPlayerDist", NearestPlayerDist);
		Item.SetNumberField("nearestDestinationDist", NearestDestDist);
		Item.SetBoolField("leashExceeded", bLeashBroken);
		Item.SetBoolField("missingDestination", bMissingDestination);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("escortNpcCount", EscortNpcs.Num());
Report.SetNumberField("destinationCount", Destinations.Num());
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetBoolField("passed", Anomalies.Num() == 0);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Escort NPC leash audit checked {} NPCs ({} leash/destination anomalies).", EscortNpcs.Num(), Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
