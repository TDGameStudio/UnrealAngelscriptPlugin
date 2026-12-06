/**
 * @version v1
 * @summary Audits AIController tick intervals relative to player distance to catch distant agents ticking every frame.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AIController
 *
 * audit-ai-controller-tick-intervals-and-budget
 */
/**
 * @begin audit-ai-controller-tick-intervals-and-budget
 * @summary Measures distance from each AAIController pawn to the nearest player pawn and flags far AI ticking with zero TickInterval.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI tick interval audit.");
}

TArray<APawn> AllPawns;
GetAllActorsOfClass(AllPawns);
TArray<FVector> PlayerLocations;
for (int32 Index = 0; Index < AllPawns.Num(); ++Index)
{
	if (AllPawns[Index] != nullptr && AllPawns[Index].IsPlayerControlled())
	{
		PlayerLocations.Add(AllPawns[Index].GetActorLocation());
	}
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

float64 FarDistanceCm = 6000.0;
FJsonArray UnthrottledFarAI;
int32 CheckedCount = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr || AI.GetPawn() == nullptr)
	{
		continue;
	}

	CheckedCount += 1;
	FVector PawnPos = AI.GetPawn().GetActorLocation();
	float64 NearestPlayerDist = 1.0e9;
	for (int32 PlayerIdx = 0; PlayerIdx < PlayerLocations.Num(); ++PlayerIdx)
	{
		float64 Dist = PawnPos.Distance(PlayerLocations[PlayerIdx]);
		if (Dist < NearestPlayerDist)
		{
			NearestPlayerDist = Dist;
		}
	}

	bool bTickingEveryFrame = (AI.IsActorTickEnabled() && AI.PrimaryActorTick.TickInterval <= 0.001f);
	if (PlayerLocations.Num() > 0 && NearestPlayerDist > FarDistanceCm && bTickingEveryFrame)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", AI.GetPawn().GetActorNameOrLabel());
		Entry.SetNumberField("nearestPlayerDistCm", NearestPlayerDist);
		Entry.SetNumberField("tickInterval", AI.PrimaryActorTick.TickInterval);
		UnthrottledFarAI.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("playerCount", PlayerLocations.Num());
Report.SetNumberField("checkedAIControllers", CheckedCount);
Report.SetNumberField("unthrottledFarAICount", UnthrottledFarAI.Num());
Report.SetArrayField("unthrottledFarAI", UnthrottledFarAI);

Log(f"AI tick budget audit: {UnthrottledFarAI.Num()} distant AI controllers ticking every frame beyond {FarDistanceCm} cm.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
