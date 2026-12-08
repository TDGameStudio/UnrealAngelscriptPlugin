/**
 * @version v1
 * @summary Configure FApp::SetFixedDeltaTime deterministic stepping for a physics repro actor, sample deterministic trajectory state, and restore original timestep settings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DeterministicStepping
 *
 * simulate-fixed-step-physics-repro
 */
/**
 * @begin simulate-fixed-step-physics-repro
 * @summary Locks FApp fixed timestep to 60Hz, steps a PhysicsRepro actor across fixed frames, records position and velocity telemetry, and restores engine timestep.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for deterministic fixed-step physics repro.");
}

bool bPrevUseFixed = FApp::UseFixedTimeStep();
double PrevFixedDt = FApp::GetFixedDeltaTime();

const double TargetFixedDt = 1.0 / 60.0;
const int32 StepCount = 10;

FApp::SetUseFixedTimeStep(true);
FApp::SetFixedDeltaTime(TargetFixedDt);

TArray<AActor> ReproActors;
GetAllActorsOfClassWithTag(FName("PhysicsRepro"), ReproActors);

FJsonArray Samples;
int32 NanVelocityCount = 0;

for (int32 Step = 0; Step < StepCount; ++Step)
{
	Engine::TickWorldFixedStep(World, TargetFixedDt);

	for (int32 Idx = 0; Idx < ReproActors.Num(); ++Idx)
	{
		AActor ActorObj = ReproActors[Idx];
		if (ActorObj == nullptr)
		{
			continue;
		}

		FVector Loc = ActorObj.GetActorLocation();
		FVector Vel = ActorObj.GetVelocity();
		if (Vel.ContainsNaN() || Loc.ContainsNaN())
		{
			NanVelocityCount += 1;
		}

		FJsonObject Sample;
		Sample.SetNumberField("step", Step);
		Sample.SetStringField("actor", ActorObj.GetActorNameOrLabel());
		Sample.SetNumberField("z", Loc.Z);
		Sample.SetNumberField("speed", Vel.Size());
		Samples.AddObject(Sample);
	}
}

FApp::SetUseFixedTimeStep(bPrevUseFixed);
FApp::SetFixedDeltaTime(PrevFixedDt);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("fixedDeltaSeconds", TargetFixedDt);
Report.SetNumberField("stepCount", StepCount);
Report.SetNumberField("reproActorCount", ReproActors.Num());
Report.SetNumberField("nanFailures", NanVelocityCount);
Report.SetBoolField("passed", NanVelocityCount == 0);
Report.SetArrayField("samples", Samples);

UE_LOGFMT(LogAngelscript, Log, "Deterministic fixed-step physics repro stepped {} frames for {} actors ({} NaN failures).", StepCount, ReproActors.Num(), NanVelocityCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
