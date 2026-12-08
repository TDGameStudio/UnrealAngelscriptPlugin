/**
 * @version v1
 * @summary Positions tagged stair-step actors into an ascending spiral staircase with uniform riser height and angular step.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * arrange-actors-along-spiral-staircase
 */
/**
 * @begin arrange-actors-along-spiral-staircase
 * @summary Places each SpiralStep actor at an incremental yaw, constant radial distance from the central column, and fixed riser elevation.
 * @topic CodeMode
 */
TArray<AActor> Steps;
GetAllActorsOfClassWithTag(FName("SpiralStep"), Steps);

FVector SpiralBase = Steps.Num() > 0 && Steps[0] != nullptr ? Steps[0].GetActorLocation() : FVector::ZeroVector;
float64 RadiusCm = 180.0;
float64 RiserHeightCm = 20.0;
float64 DegreesPerStep = 18.0;
int32 PlacedSteps = 0;

for (int32 Index = 0; Index < Steps.Num(); ++Index)
{
	AActor Step = Steps[Index];
	if (Step == nullptr)
	{
		continue;
	}

	float64 YawDeg = float64(Index) * DegreesPerStep;
	float64 AngleRad = FMath::DegreesToRadians(YawDeg);

	FVector StepLocation(
		SpiralBase.X + FMath::Cos(AngleRad) * RadiusCm,
		SpiralBase.Y + FMath::Sin(AngleRad) * RadiusCm,
		SpiralBase.Z + (float64(Index) * RiserHeightCm)
	);
	FRotator StepRotation(0.0, YawDeg, 0.0);

	Step.Modify();
	{ USceneComponent _Root = Step.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(StepLocation, false, _Sweep, true); _Root.SetWorldRotation(StepRotation, false, _Sweep, true); } }
	PlacedSteps += 1;
}

float64 TotalClimbCm = float64(PlacedSteps) * RiserHeightCm;
float64 TotalSweepDeg = float64(PlacedSteps) * DegreesPerStep;

FJsonObject Report;
Report.SetNumberField("placedSteps", PlacedSteps);
Report.SetNumberField("radiusCm", RadiusCm);
Report.SetNumberField("riserHeightCm", RiserHeightCm);
Report.SetNumberField("totalClimbCm", TotalClimbCm);
Report.SetNumberField("totalSweepDeg", TotalSweepDeg);

UE_LOGFMT(LogAngelscript, Log, "Built spiral staircase from {} steps climbing {} cm over {} degrees.", PlacedSteps, TotalClimbCm, TotalSweepDeg);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
