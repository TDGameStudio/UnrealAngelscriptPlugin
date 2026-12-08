/**
 * @version v1
 * @summary Apply distance-tiered tick interval throttling to non-pawn ambient actors beyond 100 meters and report the applied tick budget savings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * throttle-distant-ambient-actor-tick-intervals
 */
/**
 * @begin throttle-distant-ambient-actor-tick-intervals
 * @summary Adjusts SetActorTickInterval in mid-range and far-range tiers for distant non-pawn, non-controller actors to relieve GameThread load.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for distant ambient actor tick throttling.");
}

FVector AnchorPos = FVector::ZeroVector;
TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);
for (int32 PawnIdx = 0; PawnIdx < Pawns.Num(); ++PawnIdx)
{
	APawn P = Pawns[PawnIdx];
	if (P != nullptr && P.IsPlayerControlled())
	{
		AnchorPos = P.GetActorLocation();
		break;
	}
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 MidTierThrottled = 0;
int32 FarTierThrottled = 0;
FJsonArray ModifiedSamples;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || !Actor.IsActorTickEnabled())
	{
		continue;
	}

	if (Cast<APawn>(Actor) != nullptr || Cast<AController>(Actor) != nullptr || Cast<APlayerCameraManager>(Actor) != nullptr)
	{
		continue;
	}

	float64 Dist = Actor.GetActorLocation().Distance(AnchorPos);
	float32 CurrentInterval = (Actor.GetRootComponent() != nullptr ? Actor.GetRootComponent().GetComponentTickInterval() : 0.0f);
	float32 TargetInterval = 0.0f;

	if (Dist >= 25000.0 && CurrentInterval < 0.25f)
	{
		TargetInterval = 0.25f;
		FarTierThrottled += 1;
	}
	else if (Dist >= 10000.0 && Dist < 25000.0 && CurrentInterval < 0.1f)
	{
		TargetInterval = 0.1f;
		MidTierThrottled += 1;
	}

	if (TargetInterval > 0.0f)
	{
		Actor.SetActorTickInterval(TargetInterval);
		if (ModifiedSamples.Num() < 40)
		{
			FJsonObject Sample;
			Sample.SetStringField("actor", Actor.GetActorNameOrLabel());
			Sample.SetNumberField("distanceCm", Dist);
			Sample.SetNumberField("previousInterval", CurrentInterval);
			Sample.SetNumberField("newInterval", TargetInterval);
			ModifiedSamples.AddObject(Sample);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("midTierThrottled", MidTierThrottled);
Report.SetNumberField("farTierThrottled", FarTierThrottled);
Report.SetNumberField("totalThrottled", MidTierThrottled + FarTierThrottled);
Report.SetArrayField("modifiedSamples", ModifiedSamples);

UE_LOGFMT(LogAngelscript, Log, "Throttled {} mid-range and {} far-range ambient actors.", MidTierThrottled, FarTierThrottled);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
