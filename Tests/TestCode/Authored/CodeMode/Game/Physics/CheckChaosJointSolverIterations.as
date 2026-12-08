/**
 * @version v1
 * @summary Audits Chaos PBD joint constraint container counts, solver iteration settings, and residual projection errors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * check-chaos-joint-solver-iterations
 */
/**
 * @begin check-chaos-joint-solver-iterations
 * @summary Inspects Chaos FPBDJointConstraints on the active FPBDRigidsSolver to count active joints, broken states, and linear stretch violations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos joint constraint audit.");
}

Chaos::FPBDRigidsSolver Solver = World.GetPhysicsScene().GetSolver();
Chaos::FPBDJointConstraints JointConstraints = Solver.GetJointConstraints();

int32 TotalJoints = JointConstraints.NumConstraints();
int32 ActiveJoints = 0;
int32 BrokenJoints = 0;
int32 HighStretchJoints = 0;
float64 MaxLinearErrorCm = 0.0;

for (int32 Idx = 0; Idx < TotalJoints; ++Idx)
{
	Chaos::FPBDJointConstraintHandle Handle = JointConstraints.GetConstraintHandle(Idx);
	if (!Handle.IsValid())
	{
		continue;
	}

	if (Handle.IsConstraintBroken())
	{
		BrokenJoints++;
		continue;
	}

	if (Handle.IsConstraintEnabled())
	{
		ActiveJoints++;
		float64 LinearError = Handle.GetLinearImpulse().Size();
		if (LinearError > MaxLinearErrorCm)
		{
			MaxLinearErrorCm = LinearError;
		}
		if (Handle.GetConstraintSettings().bProjectionEnabled == false && LinearError > 50000.0)
		{
			HighStretchJoints++;
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalJointConstraints", TotalJoints);
Report.SetNumberField("activeJointConstraints", ActiveJoints);
Report.SetNumberField("brokenJointConstraints", BrokenJoints);
Report.SetNumberField("highStressUnprojectedJoints", HighStretchJoints);
Report.SetNumberField("maxLinearImpulse", MaxLinearErrorCm);
Report.SetNumberField("solverPositionIterations", Solver.GetPositionIterations());
Report.SetNumberField("solverVelocityIterations", Solver.GetVelocityIterations());
Report.SetNumberField("solverProjectionIterations", Solver.GetProjectionIterations());

UE_LOGFMT(LogAngelscript, Log, "Chaos joint audit: {} active, {} broken, {} high-stress unprojected.", ActiveJoints, BrokenJoints, HighStretchJoints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
