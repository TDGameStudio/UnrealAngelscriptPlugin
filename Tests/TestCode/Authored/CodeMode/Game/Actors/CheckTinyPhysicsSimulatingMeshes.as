/**
 * @version v1
 * @summary Audits physics-simulating primitives for tiny tunneling-prone bounds, non-movable mobility, or disabled collision states.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-tiny-physics-simulating-meshes
 */
/**
 * @begin check-tiny-physics-simulating-meshes
 * @summary Inspects every UPrimitiveComponent with IsSimulatingPhysics enabled and flags hazardous bounds radius, mobility, or collision mismatches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for physics simulation hygiene audit.");
}

const float64 MinSafePhysicsRadius = 5.0;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 SimulatingTotal = 0;
int32 TinyPhysicsCount = 0;
int32 NonMovablePhysicsCount = 0;
int32 NoCollisionPhysicsCount = 0;
FJsonArray Hazards;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);

	for (int32 PrimIdx = 0; PrimIdx < Primitives.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Primitives[PrimIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		SimulatingTotal += 1;
		FJsonArray Reasons;

		float64 BoundsRadius = Prim.GetBoundsRadius();
		if (BoundsRadius < MinSafePhysicsRadius)
		{
			TinyPhysicsCount += 1;
			Reasons.AddString("tiny-tunneling-bounds");
		}

		if (Prim.Mobility != EComponentMobility::Movable)
		{
			NonMovablePhysicsCount += 1;
			Reasons.AddString("non-movable-mobility");
		}

		if (Prim.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			NoCollisionPhysicsCount += 1;
			Reasons.AddString("no-collision-enabled");
		}

		if (Reasons.Num() > 0)
		{
			FJsonObject Hazard;
			Hazard.SetStringField("actor", Actor.GetActorNameOrLabel());
			Hazard.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Hazard.SetNumberField("boundsRadius", BoundsRadius);
			Hazard.SetArrayField("reasons", Reasons);
			Hazards.AddObject(Hazard);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalSimulatingPrimitives", SimulatingTotal);
Report.SetNumberField("tinyPhysicsCount", TinyPhysicsCount);
Report.SetNumberField("nonMovablePhysicsCount", NonMovablePhysicsCount);
Report.SetNumberField("noCollisionPhysicsCount", NoCollisionPhysicsCount);
Report.SetArrayField("hazards", Hazards);

UE_LOGFMT(LogAngelscript, Log, "Physics hygiene audit: {} simulating primitives, {} hazardous configurations.", SimulatingTotal, Hazards.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
