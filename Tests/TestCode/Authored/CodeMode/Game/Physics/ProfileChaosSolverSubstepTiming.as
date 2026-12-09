/**
 * @summary Profiles Chaos FPBDRigidsSolver substep counts, async physics tick lag, and per-stage evolution timings.
 * @topic CodeMode, GameHost, Game, Physics, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:ChaosPhysics, Cap:RuntimeDeepDebug
 */

/**
 * @begin profile-chaos-solver-substep-and-advance-timing
 * @summary Reads Chaos solver substep delta times, async mode flags, and evolution stage timings to diagnose physics frame spikes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos solver timing profile.");
}

Chaos::FPBDRigidsSolver Solver = World.GetPhysicsScene().GetSolver();
float64 LastDt = Solver.GetLastDt();
float64 SolverTime = Solver.GetSolverTime();
int32 CurrentFrame = Solver.GetCurrentFrame();
bool bUsingAsync = Solver.IsUsingAsyncResults();
float64 AsyncDt = Solver.GetAsyncDeltaTime();

FChaosSolverStageTimings Timings = ChaosDebug::GetLastStepStageTimings(Solver);
float64 TotalStepMs = Timings.BroadphaseMs + Timings.NarrowphaseMs + Timings.IntegrateMs + Timings.SolveConstraintsMs;
bool bSpikeDetected = TotalStepMs > 4.0;

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("solverFrame", CurrentFrame);
Report.SetNumberField("solverTimeSec", SolverTime);
Report.SetNumberField("lastDeltaTimeSec", LastDt);
Report.SetBoolField("usingAsyncResults", bUsingAsync);
Report.SetNumberField("asyncDeltaTimeSec", AsyncDt);
Report.SetNumberField("broadphaseMs", Timings.BroadphaseMs);
Report.SetNumberField("narrowphaseMs", Timings.NarrowphaseMs);
Report.SetNumberField("integrateMs", Timings.IntegrateMs);
Report.SetNumberField("solveConstraintsMs", Timings.SolveConstraintsMs);
Report.SetNumberField("totalStepMs", TotalStepMs);
Report.SetBoolField("spikeDetected", bSpikeDetected);

if (bSpikeDetected)
{
	UE_LOGFMT(LogAngelscript, Warning, "Chaos solver step took {} ms (broadphase {} ms, solve {} ms).", TotalStepMs, Timings.BroadphaseMs, Timings.SolveConstraintsMs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Chaos solver step timing nominal: {} ms on frame {}.", TotalStepMs, CurrentFrame);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
