/**
 * @version v1
 * @summary Audits moving actors with navigation-relevant primitives that trigger excessive dynamic NavMesh dirtying.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-dynamic-nav-obstacle-impact
 */
/**
 * @begin check-dynamic-nav-obstacle-impact
 * @summary Scans runtime actors whose primitives affect navigation while simulating physics or moving rapidly to spot navmesh rebuild thrash.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dynamic navigation obstacle audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray ThrashingObstacles;
int32 TotalNavRelevantPrimitives = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr || Cast<APawn>(Actor) != nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	float64 ActorSpeed = Actor.GetVelocity().Size();

	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr)
		{
			continue;
		}

		bool bAffectsNav = NavDebug::DoesComponentAffectNavigation(Prim);
		if (!bAffectsNav)
		{
			continue;
		}

		TotalNavRelevantPrimitives += 1;
		bool bSimPhysics = Prim.IsSimulatingPhysics();
		int32 DirtyCount = NavDebug::GetComponentNavDirtyCount(Prim);
		if ((bSimPhysics || ActorSpeed > 25.0) && DirtyCount > 5)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", Prim.GetName());
			Entry.SetBoolField("simulatingPhysics", bSimPhysics);
			Entry.SetNumberField("speed", ActorSpeed);
			Entry.SetNumberField("recentDirtyCount", DirtyCount);
			ThrashingObstacles.AddObject(Entry);
			Warning(f"Dynamic nav obstacle {Actor.GetActorNameOrLabel()}.{Prim.GetName()} triggered {DirtyCount} nav dirty updates.");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("navRelevantPrimitives", TotalNavRelevantPrimitives);
Report.SetNumberField("thrashingObstacleCount", ThrashingObstacles.Num());
Report.SetArrayField("thrashingObstacles", ThrashingObstacles);

Log(f"Dynamic nav obstacle audit: {ThrashingObstacles.Num()} thrashing obstacles out of {TotalNavRelevantPrimitives} nav-relevant primitives.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
