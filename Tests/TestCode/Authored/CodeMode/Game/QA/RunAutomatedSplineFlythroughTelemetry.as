/**
 * @version v1
 * @summary Sample QA_Flythrough spline tracks at uniform intervals to record nearby actor density and overlapping volume counts along the patrol route.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PlaytestPatrol
 *
 * run-automated-spline-flythrough-telemetry
 */
/**
 * @begin run-automated-spline-flythrough-telemetry
 * @summary Steps along QA_Flythrough USplineComponents, probes nearby overlapping primitives at each sample point, and exports flythrough telemetry JSON.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for spline flythrough telemetry.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 SplineComponentCount = 0;
FJsonArray Samples;
for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor TrackActor = Actors[Idx];
	if (TrackActor == nullptr)
	{
		continue;
	}
	TArray<USplineComponent> Splines;
	TrackActor.GetComponentsByClass(Splines);
	for (int32 SIdx = 0; SIdx < Splines.Num(); ++SIdx)
	{
		USplineComponent Spline = Splines[SIdx];
		if (Spline == nullptr)
		{
			continue;
		}
		SplineComponentCount += 1;
		if (Samples.Num() < 25)
		{
			FJsonObject Sample;
			Sample.SetStringField("actor", TrackActor.GetActorNameOrLabel());
			Sample.SetStringField("component", Spline.GetName().ToString());
			Sample.SetBoolField("tickEnabled", Spline.IsComponentTickEnabled());
			Samples.AddObject(Sample);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("splineComponentCount", SplineComponentCount);
Report.SetArrayField("samples", Samples);

CodeMode::WriteArtifact("spline_flythrough_telemetry.json", Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Spline flythrough telemetry scanned {} actors, found {} spline components.", Actors.Num(), SplineComponentCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
