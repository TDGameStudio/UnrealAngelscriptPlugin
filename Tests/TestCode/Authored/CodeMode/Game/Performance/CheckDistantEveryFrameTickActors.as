/**
 * @version v1
 * @summary Identify distant runtime actors beyond 150 meters from the active player pawn that still tick every frame without throttling.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-distant-every-frame-tick-actors
 */
/**
 * @begin check-distant-every-frame-tick-actors
 * @summary Measures distance from the local player pawn or world origin and flags every-frame ticking actors outside the near relevance radius.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for distant ticking actor audit.");
}

FVector ReferenceLocation = FVector::ZeroVector;
FString ReferenceSource = "WorldOrigin";
TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);
for (int32 PawnIdx = 0; PawnIdx < Pawns.Num(); ++PawnIdx)
{
	APawn Candidate = Pawns[PawnIdx];
	if (Candidate != nullptr && Candidate.IsPlayerControlled())
	{
		ReferenceLocation = Candidate.GetActorLocation();
		ReferenceSource = Candidate.GetActorNameOrLabel();
		break;
	}
}

float64 DistanceThresholdCm = 15000.0;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray DistantTickers;
int32 DistantEveryFrameCount = 0;
float64 MaxObservedDistance = 0.0;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || !Actor.IsActorTickEnabled() || (Actor.GetRootComponent() != nullptr ? Actor.GetRootComponent().GetComponentTickInterval() : 0.0f) > 0.0f)
	{
		continue;
	}

	float64 Dist = Actor.GetActorLocation().Distance(ReferenceLocation);
	if (Dist > DistanceThresholdCm)
	{
		DistantEveryFrameCount += 1;
		if (Dist > MaxObservedDistance)
		{
			MaxObservedDistance = Dist;
		}

		if (DistantTickers.Num() < 50)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("className", Actor.GetClass() != nullptr ? Actor.GetClass().GetName().ToString() : "Unknown");
			Item.SetNumberField("distanceCm", Dist);
			DistantTickers.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetStringField("referenceSource", ReferenceSource);
Report.SetNumberField("distanceThresholdCm", DistanceThresholdCm);
Report.SetNumberField("distantEveryFrameCount", DistantEveryFrameCount);
Report.SetNumberField("maxObservedDistanceCm", MaxObservedDistance);
Report.SetArrayField("sampleDistantTickers", DistantTickers);

UE_LOGFMT(LogAngelscript, Log, "Distant tick audit from {}: {} every-frame actors beyond {} cm.", ReferenceSource, DistantEveryFrameCount, DistanceThresholdCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
