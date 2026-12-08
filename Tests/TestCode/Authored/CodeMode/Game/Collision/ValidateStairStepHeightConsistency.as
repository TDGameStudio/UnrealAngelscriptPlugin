/**
 * @version v1
 * @summary Steps along tagged staircase actors with closely spaced vertical traces to verify step riser heights stay within character step-up limits.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-stair-step-height-consistency
 */
/**
 * @begin validate-stair-step-height-consistency
 * @summary Probes elevation deltas along Staircase actors every 15 cm and flags riser jumps exceeding the 35 cm max step height.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for staircase riser audit.");
}

TArray<AActor> Stairs;
GetAllActorsOfClassWithTag(FName("Staircase"), Stairs);

const float64 MaxStepHeightCm = 35.0;
const float64 ProbeStepCm = 15.0;
const int32 ProbeSteps = 16;
int32 HighRiserViolations = 0;
float64 TallestRiserCm = 0.0;
FJsonArray Violations;

for (int32 Index = 0; Index < Stairs.Num(); ++Index)
{
	AActor Stair = Stairs[Index];
	if (Stair == nullptr)
	{
		continue;
	}

	FVector Base = Stair.GetActorLocation();
	FVector Forward = Stair.GetActorRotation().Vector().GetSafeNormal();
	bool bHasPrev = false;
	float64 PrevZ = 0.0;

	for (int32 StepIdx = 0; StepIdx < ProbeSteps; ++StepIdx)
	{
		FVector XY = Base + Forward * (float64(StepIdx) * ProbeStepCm);
		FVector Start = FVector(XY.X, XY.Y, Base.Z + 600.0);
		FVector End = FVector(XY.X, XY.Y, Base.Z - 200.0);

		FCollisionQueryParams Params;
		FHitResult Hit;
		if (!World.LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_WorldStatic, Params))
		{
			bHasPrev = false;
			continue;
		}

		if (bHasPrev)
		{
			float64 DeltaZ = FMath::Abs(Hit.ImpactPoint.Z - PrevZ);
			if (DeltaZ > TallestRiserCm)
			{
				TallestRiserCm = DeltaZ;
			}
			if (DeltaZ > MaxStepHeightCm)
			{
				HighRiserViolations += 1;
				FJsonObject Item;
				Item.SetStringField("staircase", Stair.GetActorNameOrLabel());
				Item.SetNumberField("probeIndex", StepIdx);
				Item.SetNumberField("riserDeltaCm", DeltaZ);
				Violations.AddObject(Item);
			}
		}

		PrevZ = Hit.ImpactPoint.Z;
		bHasPrev = true;
	}
}

FJsonObject Report;
Report.SetNumberField("staircasesAudited", Stairs.Num());
Report.SetNumberField("highRiserViolations", HighRiserViolations);
Report.SetNumberField("tallestRiserCm", TallestRiserCm);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Staircase step-height audit checked {} stairs: {} violations (tallest riser {} cm).", Stairs.Num(), HighRiserViolations, TallestRiserCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
