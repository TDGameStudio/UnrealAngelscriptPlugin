/**
 * @version v1
 * @summary Query ChaosDebug::GetSceneStats before and after waking simulating primitives in a PhysicsStress zone to assert solver island and contact stability.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * assert-chaos-solver-stability-under-stress
 */
/**
 * @begin assert-chaos-solver-stability-under-stress
 * @summary Captures Chaos solver awake body, island, and contact counts before and after waking physics primitives and enforces QA stability ceilings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Chaos solver stability assertion.");
}

FChaosSceneStats BeforeStats = ChaosDebug::GetSceneStats(World);

TArray<AActor> StressActors;
GetAllActorsOfClassWithTag(FName("PhysicsStress"), StressActors);
int32 WokenComponents = 0;

for (int32 Idx = 0; Idx < StressActors.Num(); ++Idx)
{
	AActor ActorObj = StressActors[Idx];
	if (ActorObj == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	ActorObj.GetComponentsByClass(Prims);
	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		if (Prims[PrimIdx] != nullptr && Prims[PrimIdx].IsSimulatingPhysics())
		{
			Prims[PrimIdx].WakeAllRigidBodies();
			WokenComponents += 1;
		}
	}
}

FChaosSceneStats AfterStats = ChaosDebug::GetSceneStats(World);

const int32 MaxAwakeBodies = 1024;
const int32 MaxContacts = 8192;
bool bWithinBudget = (AfterStats.AwakeBodyCount <= MaxAwakeBodies) && (AfterStats.ContactCount <= MaxContacts);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("wokenComponents", WokenComponents);
Report.SetNumberField("beforeAwakeBodies", BeforeStats.AwakeBodyCount);
Report.SetNumberField("afterAwakeBodies", AfterStats.AwakeBodyCount);
Report.SetNumberField("afterIslandCount", AfterStats.IslandCount);
Report.SetNumberField("afterContactCount", AfterStats.ContactCount);
Report.SetBoolField("passed", bWithinBudget);

UE_LOGFMT(LogAngelscript, Log, "Chaos solver stability check woke {} primitives (awake={}, islands={}, contacts={}).", WokenComponents, AfterStats.AwakeBodyCount, AfterStats.IslandCount, AfterStats.ContactCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
