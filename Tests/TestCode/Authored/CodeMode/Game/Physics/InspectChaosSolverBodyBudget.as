/**
 * @version v1
 * @summary Inspects Chaos FPBDRigidsSolver active, sleeping, kinematic, and static particle counts against runtime frame budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * inspect-chaos-solver-active-and-sleeping-budget
 */
/**
 * @begin inspect-chaos-solver-active-and-sleeping-budget
 * @summary Queries the world's FPhysScene Chaos FPBDRigidsSolver particle pools to report active rigid body ratios and flag budget overruns.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos solver particle inspection.");
}

FPhysScene_Chaos Scene = World.GetPhysicsScene();
if (Scene == nullptr)
{
	Throw("World does not own an initialized Chaos physics scene.");
}

Chaos::FPBDRigidsSolver Solver = Scene.GetSolver();
if (Solver == nullptr)
{
	Throw("Chaos FPBDRigidsSolver is unavailable on the active physics scene.");
}

Chaos::FPBDRigidsEvolutionGBF Evolution = Solver.GetEvolution();
Chaos::FPBDRigidsSOAs Particles = Evolution.GetParticles();

int32 ActiveDynamicCount = Particles.GetActiveParticlesView().Num();
int32 NonDisabledDynamicCount = Particles.GetNonDisabledDynamicView().Num();
int32 KinematicCount = Particles.GetActiveKinematicParticlesView().Num();
int32 StaticCount = Particles.GetNonDisabledStaticView().Num();
int32 SleepingDynamicCount = FMath::Max(NonDisabledDynamicCount - ActiveDynamicCount, 0);

int32 ActiveBudget = 512;
bool bOverBudget = ActiveDynamicCount > ActiveBudget;
float64 AwakeRatio = NonDisabledDynamicCount > 0 ? (float64(ActiveDynamicCount) / float64(NonDisabledDynamicCount)) : 0.0;

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("activeDynamicParticles", ActiveDynamicCount);
Report.SetNumberField("sleepingDynamicParticles", SleepingDynamicCount);
Report.SetNumberField("activeKinematicParticles", KinematicCount);
Report.SetNumberField("staticParticles", StaticCount);
Report.SetNumberField("awakeDynamicRatio", AwakeRatio);
Report.SetNumberField("activeBudget", ActiveBudget);
Report.SetBoolField("overBudget", bOverBudget);

if (bOverBudget)
{
	UE_LOGFMT(LogAngelscript, Warning, "Chaos solver active dynamic particle count ({}) exceeds budget ({}).", ActiveDynamicCount, ActiveBudget);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Chaos solver particles: {} active, {} sleeping, {} kinematic, {} static.", ActiveDynamicCount, SleepingDynamicCount, KinematicCount, StaticCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
