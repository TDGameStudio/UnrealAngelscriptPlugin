/**
 * @version v1
 * @summary Detects simulating primitive components with incompatible collision modes or non-movable mobility settings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * detect-static-collision-enabled-on-simulating-actors
 */
/**
 * @begin detect-static-collision-enabled-on-simulating-actors
 * @summary Audits simulating primitives for NoCollision, QueryOnly, or non-movable mobility configurations that cause fallthrough or solver warnings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for collision mode mismatch audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 SimulatingCount = 0;
int32 MismatchCount = 0;
FJsonArray Mismatches;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		SimulatingCount++;
		ECollisionEnabled CollisionMode = Prim.GetCollisionEnabled();
		bool bNoPhysicsCollision = CollisionMode == ECollisionEnabled::NoCollision || CollisionMode == ECollisionEnabled::QueryOnly;
		bool bNotMovable = Prim.Mobility != EComponentMobility::Movable;

		if (bNoPhysicsCollision || bNotMovable)
		{
			MismatchCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", f"{Prim.GetName()}");
			Item.SetBoolField("missingPhysicsCollision", bNoPhysicsCollision);
			Item.SetBoolField("notMovable", bNotMovable);
			Item.SetStringField("profile", f"{Prim.GetCollisionProfileName()}");
			Mismatches.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("simulatingCount", SimulatingCount);
Report.SetNumberField("mismatchCount", MismatchCount);
Report.SetArrayField("mismatches", Mismatches);

if (MismatchCount > 0)
{
	Warning(f"Detected {MismatchCount} simulating primitives with invalid collision mode or mobility.");
}
else
{
	Log(f"All {SimulatingCount} simulating primitives have valid movable physics collision settings.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
