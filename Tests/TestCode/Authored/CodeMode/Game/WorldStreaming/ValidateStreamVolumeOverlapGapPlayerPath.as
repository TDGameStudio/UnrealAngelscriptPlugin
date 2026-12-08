/**
 * @version v1
 * @summary Samples points along active pawn forward trajectories to detect streaming volume dead-zone gaps that trigger sublevel unload thrashing.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LevelStreaming
 *
 * validate-stream-volume-overlap-gap-player-path
 */
/**
 * @begin validate-stream-volume-overlap-gap-player-path
 * @summary Steps ahead of each live APawn along its forward vector and verifies continuous ALevelStreamingVolume coverage across sample stations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for streaming volume trajectory gap check.");
}

TArray<ALevelStreamingVolume> Volumes;
GetAllActorsOfClass(Volumes);

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

const int32 SampleSteps = 10;
const float64 StepDistanceCm = 500.0;

int32 PawnsEvaluated = 0;
int32 GapSampleCount = 0;
FJsonArray GapSamples;

for (int32 PawnIdx = 0; PawnIdx < Pawns.Num(); ++PawnIdx)
{
	APawn Pawn = Pawns[PawnIdx];
	if (Pawn == nullptr)
	{
		continue;
	}

	PawnsEvaluated += 1;
	FVector StartLoc = Pawn.GetActorLocation();
	FVector ForwardDir = Pawn.GetActorRotation().Vector();

	for (int32 StepIdx = 1; StepIdx <= SampleSteps; ++StepIdx)
	{
		FVector ProbeLoc = StartLoc + ForwardDir * (StepDistanceCm * float64(StepIdx));
		bool bInsideAny = false;

		for (int32 VolIdx = 0; VolIdx < Volumes.Num(); ++VolIdx)
		{
			ALevelStreamingVolume Volume = Volumes[VolIdx];
			if (Volume == nullptr || Volume.IsHidden())
			{
				continue;
			}
			FVector Origin;
			FVector Extent;
			Volume.GetActorBounds(false, Origin, Extent);
			if (FMath::Abs(ProbeLoc.X - Origin.X) <= Extent.X &&
				FMath::Abs(ProbeLoc.Y - Origin.Y) <= Extent.Y &&
				FMath::Abs(ProbeLoc.Z - Origin.Z) <= Extent.Z)
			{
				bInsideAny = true;
				break;
			}
		}

		if (!bInsideAny && Volumes.Num() > 0)
		{
			GapSampleCount += 1;
			FJsonObject Sample;
			Sample.SetStringField("pawn", Pawn.GetActorNameOrLabel());
			Sample.SetNumberField("aheadDistanceCm", StepDistanceCm * float64(StepIdx));
			Sample.SetNumberField("probeX", ProbeLoc.X);
			Sample.SetNumberField("probeY", ProbeLoc.Y);
			Sample.SetNumberField("probeZ", ProbeLoc.Z);
			GapSamples.AddObject(Sample);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("streamingVolumeCount", Volumes.Num());
Report.SetNumberField("pawnsEvaluated", PawnsEvaluated);
Report.SetNumberField("sampleStepsPerPawn", SampleSteps);
Report.SetNumberField("gapSampleCount", GapSampleCount);
Report.SetArrayField("gapSamples", GapSamples);

UE_LOGFMT(LogAngelscript, Log, "Streaming volume trajectory check: {} uncovered look-ahead samples across {} pawns.", GapSampleCount, PawnsEvaluated);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
