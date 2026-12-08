/**
 * @version v1
 * @summary Audits long-range sniper sightlines between vantage points and objective markers using multi-hit visibility traces.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-sniper-sightline-occlusion
 */
/**
 * @begin check-sniper-sightline-occlusion
 * @summary Casts LineTraceMultiByChannel rays from VantagePoint actors to ObjectiveMarker actors and tallies intervening occluders.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for sniper sightline occlusion audit.");
}

TArray<AActor> Vantages;
GetAllActorsOfClassWithTag(FName("VantagePoint"), Vantages);

TArray<AActor> Objectives;
GetAllActorsOfClassWithTag(FName("ObjectiveMarker"), Objectives);

int32 ClearLongSightlines = 0;
int32 SingleOccluderLanes = 0;
int32 HeavilyOccludedLanes = 0;
FJsonArray LaneDetails;

for (int32 VIdx = 0; VIdx < Vantages.Num(); ++VIdx)
{
	AActor Vantage = Vantages[VIdx];
	if (Vantage == nullptr)
	{
		continue;
	}

	FVector Start = Vantage.GetActorLocation() + FVector(0.0, 0.0, 150.0);
	for (int32 OIdx = 0; OIdx < Objectives.Num(); ++OIdx)
	{
		AActor Obj = Objectives[OIdx];
		if (Obj == nullptr)
		{
			continue;
		}

		FVector End = Obj.GetActorLocation() + FVector(0.0, 0.0, 120.0);
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Vantage);
		Params.AddIgnoredActor(Obj);

		TArray<FHitResult> Hits;
		World.LineTraceMultiByChannel(Hits, Start, End, ECollisionChannel::ECC_Visibility, Params);

		if (Hits.Num() == 0)
		{
			ClearLongSightlines += 1;
		}
		else if (Hits.Num() == 1)
		{
			SingleOccluderLanes += 1;
		}
		else
		{
			HeavilyOccludedLanes += 1;
		}

		FJsonObject Lane;
		Lane.SetStringField("vantage", Vantage.GetActorNameOrLabel());
		Lane.SetStringField("objective", Obj.GetActorNameOrLabel());
		Lane.SetNumberField("distanceCm", (End - Start).Size());
		Lane.SetNumberField("occluderCount", Hits.Num());
		LaneDetails.AddObject(Lane);
	}
}

FJsonObject Report;
Report.SetNumberField("vantagePoints", Vantages.Num());
Report.SetNumberField("objectives", Objectives.Num());
Report.SetNumberField("clearLongSightlines", ClearLongSightlines);
Report.SetNumberField("singleOccluderLanes", SingleOccluderLanes);
Report.SetNumberField("heavilyOccludedLanes", HeavilyOccludedLanes);
Report.SetArrayField("lanes", LaneDetails);

UE_LOGFMT(LogAngelscript, Log, "Sniper sightline audit: {} clear, {} single-occluder, {} multi-occluder.", ClearLongSightlines, SingleOccluderLanes, HeavilyOccludedLanes);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
