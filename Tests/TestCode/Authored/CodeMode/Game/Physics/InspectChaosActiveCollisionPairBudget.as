/**
 * @version v1
 * @summary Inspects Chaos FPBDRigidsSolver active collision constraint pairs, manifold counts, and deep penetration contacts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * inspect-chaos-active-collision-pair-budget
 */
/**
 * @begin inspect-chaos-active-collision-pair-budget
 * @summary Walks Chaos FPBDCollisionConstraints on the active solver to count active contact pairs, manifold points, and deep interpenetrations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos collision pair inspection.");
}

Chaos::FPBDRigidsSolver Solver = World.GetPhysicsScene().GetSolver();
Chaos::FPBDCollisionConstraints CollisionConstraints = Solver.GetEvolution().GetCollisionConstraints();

int32 ActivePairCount = CollisionConstraints.NumConstraints();
int32 TotalManifoldPoints = 0;
int32 DeepPenetrationCount = 0;
float64 WorstPenetrationCm = 0.0;
float64 DeepThresholdCm = 8.0;

for (int32 Idx = 0; Idx < ActivePairCount; ++Idx)
{
	Chaos::FPBDCollisionConstraint Contact = CollisionConstraints.GetConstraint(Idx);
	int32 NumPoints = Contact.NumManifoldPoints();
	TotalManifoldPoints += NumPoints;

	for (int32 PtIdx = 0; PtIdx < NumPoints; ++PtIdx)
	{
		float64 Phi = Contact.GetManifoldPointPhi(PtIdx);
		if (Phi < 0.0)
		{
			float64 Penetration = -Phi;
			if (Penetration > WorstPenetrationCm)
			{
				WorstPenetrationCm = Penetration;
			}
			if (Penetration >= DeepThresholdCm)
			{
				DeepPenetrationCount++;
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("activeCollisionPairs", ActivePairCount);
Report.SetNumberField("totalManifoldPoints", TotalManifoldPoints);
Report.SetNumberField("deepPenetrationContacts", DeepPenetrationCount);
Report.SetNumberField("worstPenetrationCm", WorstPenetrationCm);

if (DeepPenetrationCount > 0 || ActivePairCount > 4000)
{
	UE_LOGFMT(LogAngelscript, Warning, "Chaos contact stress: {} pairs, {} deep penetrations (max {} cm).", ActivePairCount, DeepPenetrationCount, WorstPenetrationCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Chaos collision pairs within nominal budget: {} pairs, {} manifold points.", ActivePairCount, TotalManifoldPoints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
