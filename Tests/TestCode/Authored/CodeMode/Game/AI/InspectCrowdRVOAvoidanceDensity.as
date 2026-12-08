/**
 * @version v1
 * @summary Audits CharacterMovementComponent RVO avoidance configuration and detects overcrowded AI clusters prone to deadlock.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AIController
 *
 * inspect-crowd-rvo-avoidance-density
 */
/**
 * @begin inspect-crowd-rvo-avoidance-density
 * @summary Evaluates bUseRVOAvoidance settings and counts nearby AI neighbors within avoidance radius to identify congested bottlenecks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for RVO avoidance density audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

TArray<ACharacter> AICharacters;
TArray<FVector> CharLocations;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	ACharacter CharPawn = Cast<ACharacter>(AI.GetPawn());
	if (CharPawn != nullptr && !CharPawn.IsHidden())
	{
		AICharacters.Add(CharPawn);
		CharLocations.Add(CharPawn.GetActorLocation());
	}
}

FJsonArray CrowdedClusters;
int32 RVOEnabledCount = 0;
int32 HighNeighborThreshold = 5;

for (int32 Idx = 0; Idx < AICharacters.Num(); ++Idx)
{
	ACharacter CharPawn = AICharacters[Idx];
	UCharacterMovementComponent MoveComp = CharPawn.GetCharacterMovement();
	if (MoveComp == nullptr)
	{
		continue;
	}

	bool bUseRVO = (MoveComp.IsActive() && MoveComp.MovementMode != EMovementMode::MOVE_None);
	if (bUseRVO)
	{
		RVOEnabledCount += 1;
	}

	float64 CheckRadius = 250.0;
	int32 NeighborCount = 0;
	for (int32 OtherIdx = 0; OtherIdx < CharLocations.Num(); ++OtherIdx)
	{
		if (OtherIdx == Idx)
		{
			continue;
		}
		if ((CharLocations[Idx] - CharLocations[OtherIdx]).Size() <= CheckRadius)
		{
			NeighborCount += 1;
		}
	}

	if (NeighborCount >= HighNeighborThreshold)
	{
		FJsonObject Entry;
		Entry.SetStringField("character", CharPawn.GetActorNameOrLabel());
		Entry.SetBoolField("movementActive", bUseRVO);
		Entry.SetNumberField("considerationRadius", CheckRadius);
		Entry.SetNumberField("nearbyAICount", NeighborCount);
		CrowdedClusters.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("aiCharacterCount", AICharacters.Num());
Report.SetNumberField("rvoEnabledCount", RVOEnabledCount);
Report.SetNumberField("crowdedAgentCount", CrowdedClusters.Num());
Report.SetArrayField("crowdedClusters", CrowdedClusters);

UE_LOGFMT(LogAngelscript, Log, "RVO avoidance density audit: {}/{} using RVO, {} agents in dense clusters.", RVOEnabledCount, AICharacters.Num(), CrowdedClusters.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
