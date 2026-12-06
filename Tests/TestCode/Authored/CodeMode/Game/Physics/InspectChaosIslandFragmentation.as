/**
 * @version v1
 * @summary Audits Chaos simulation island counts, awake island ratios, and oversized single-island rigid body pileups.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * inspect-chaos-island-fragmentation
 */
/**
 * @begin inspect-chaos-island-fragmentation
 * @summary Iterates Chaos FPBDIslandManager islands on the active FPBDRigidsSolver to detect giant islands that serialize parallel constraint solving.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos island inspection.");
}

FPhysScene_Chaos Scene = World.GetPhysicsScene();
Chaos::FPBDRigidsSolver Solver = Scene.GetSolver();
Chaos::FPBDIslandManager IslandManager = Solver.GetEvolution().GetIslandManager();

int32 TotalIslands = IslandManager.GetNumIslands();
int32 AwakeIslands = 0;
int32 SleepingIslands = 0;
int32 GiantIslandCount = 0;
int32 LargestIslandParticles = 0;
int32 GiantIslandThreshold = 64;
FJsonArray GiantIslands;

for (int32 IslandIdx = 0; IslandIdx < TotalIslands; ++IslandIdx)
{
	Chaos::FPBDIsland Island = IslandManager.GetIsland(IslandIdx);
	if (Island == nullptr)
	{
		continue;
	}

	bool bSleeping = Island.IsSleeping();
	int32 NumParticles = Island.GetNumParticles();
	int32 NumConstraints = Island.GetNumConstraints();

	if (bSleeping)
	{
		SleepingIslands++;
	}
	else
	{
		AwakeIslands++;
	}

	if (NumParticles > LargestIslandParticles)
	{
		LargestIslandParticles = NumParticles;
	}

	if (!bSleeping && NumParticles >= GiantIslandThreshold)
	{
		GiantIslandCount++;
		FJsonObject Item;
		Item.SetNumberField("islandIndex", IslandIdx);
		Item.SetNumberField("particleCount", NumParticles);
		Item.SetNumberField("constraintCount", NumConstraints);
		GiantIslands.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("totalIslands", TotalIslands);
Report.SetNumberField("awakeIslands", AwakeIslands);
Report.SetNumberField("sleepingIslands", SleepingIslands);
Report.SetNumberField("largestIslandParticles", LargestIslandParticles);
Report.SetNumberField("giantIslandCount", GiantIslandCount);
Report.SetArrayField("giantIslands", GiantIslands);

if (GiantIslandCount > 0)
{
	Warning(f"Detected {GiantIslandCount} giant awake Chaos islands (largest has {LargestIslandParticles} particles).");
}
else
{
	Log(f"Chaos island manager healthy: {TotalIslands} total ({AwakeIslands} awake, {SleepingIslands} sleeping).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
