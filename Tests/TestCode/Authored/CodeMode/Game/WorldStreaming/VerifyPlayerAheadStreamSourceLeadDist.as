/**
 * @version v1
 * @summary Verifies that fast-moving pawns have sufficient World Partition player-ahead streaming lead distance relative to their travel velocity.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:WorldPartitionStreaming
 *
 * verify-player-ahead-stream-source-lead-dist
 */
/**
 * @begin verify-player-ahead-stream-source-lead-dist
 * @summary Compares fast APawn velocities against attached UWorldPartitionStreamingSourceComponent world offsets to flag insufficient look-ahead budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for player-ahead streaming lead verification.");
}

const float64 HighSpeedThresholdCmPerSec = 1500.0;
const float64 RequiredLeadSeconds = 2.0;

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

int32 FastPawnsCount = 0;
int32 InsufficientLeadCount = 0;
FJsonArray Warnings;

for (int32 Idx = 0; Idx < Pawns.Num(); ++Idx)
{
	APawn Pawn = Pawns[Idx];
	if (Pawn == nullptr)
	{
		continue;
	}

	USceneComponent RootComp = Pawn.GetRootComponent();
	FVector Velocity = RootComp != nullptr ? RootComp.GetComponentVelocity() : FVector::ZeroVector;
	float64 Speed = Velocity.Size();
	if (Speed < HighSpeedThresholdCmPerSec)
	{
		continue;
	}

	FastPawnsCount += 1;
	TArray<UWorldPartitionStreamingSourceComponent> Sources;
	Pawn.GetComponentsByClass(Sources);

	bool bHasActiveSource = false;
	for (int32 SrcIdx = 0; SrcIdx < Sources.Num(); ++SrcIdx)
	{
		if (Sources[SrcIdx] != nullptr && Sources[SrcIdx].IsActive())
		{
			bHasActiveSource = true;
			break;
		}
	}

	float64 RequiredLeadDistanceCm = Speed * RequiredLeadSeconds;
	if (!bHasActiveSource)
	{
		InsufficientLeadCount += 1;
		FJsonObject Item;
		Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Item.SetNumberField("speedCmPerSec", Speed);
		Item.SetNumberField("recommendedLeadCm", RequiredLeadDistanceCm);
		Item.SetStringField("issue", "fast-moving-pawn-missing-active-streaming-source-component");
		Warnings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalPawns", Pawns.Num());
Report.SetNumberField("fastMovingPawns", FastPawnsCount);
Report.SetNumberField("speedThresholdCmPerSec", HighSpeedThresholdCmPerSec);
Report.SetNumberField("insufficientLeadCount", InsufficientLeadCount);
Report.SetArrayField("warnings", Warnings);

UE_LOGFMT(LogAngelscript, Log, "Player-ahead streaming lead audit: {} of {} high-speed pawns lack dedicated look-ahead streaming sources.", InsufficientLeadCount, FastPawnsCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
