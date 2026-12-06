/**
 * @version v1
 * @summary Audits primitive components that simulate physics without physics-enabled collision, preventing silent fall-through bugs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-simulating-no-collision-components
 */
/**
 * @begin check-simulating-no-collision-components
 * @summary Inspects all primitive components where IsSimulatingPhysics is true and flags any whose CollisionEnabled mode excludes physics.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for physics collision audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 SimulatingCount = 0;
int32 BrokenPhysicsCount = 0;
FJsonArray BrokenList;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(Prims);
	for (int32 CompIdx = 0; CompIdx < Prims.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Prims[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		SimulatingCount += 1;
		ECollisionEnabled Mode = Prim.GetCollisionEnabled();
		bool bHasPhysicsCollision = (Mode == ECollisionEnabled::PhysicsOnly || Mode == ECollisionEnabled::QueryAndPhysics);
		if (!bHasPhysicsCollision)
		{
			BrokenPhysicsCount += 1;
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", Prim.GetName().ToString());
			Entry.SetStringField("profile", Prim.GetCollisionProfileName().ToString());
			Entry.SetBoolField("isQueryOnly", Mode == ECollisionEnabled::QueryOnly);
			BrokenList.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("simulatingPrimitives", SimulatingCount);
Report.SetNumberField("brokenPhysicsCollisionCount", BrokenPhysicsCount);
Report.SetArrayField("brokenComponents", BrokenList);

if (BrokenPhysicsCount > 0)
{
	Warning(f"Found {BrokenPhysicsCount} simulating physics primitives without physics collision enabled.");
}
Log(f"Audited {SimulatingCount} simulating physics components; {BrokenPhysicsCount} lack physics collision.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
