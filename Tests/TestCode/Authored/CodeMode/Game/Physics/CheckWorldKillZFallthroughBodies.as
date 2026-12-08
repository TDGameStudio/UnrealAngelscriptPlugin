/**
 * @version v1
 * @summary Detects simulating rigid bodies falling below the playable floor or approaching the world KillZ boundary.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * check-world-kill-z-fallthrough-bodies
 */
/**
 * @begin check-world-kill-z-fallthrough-bodies
 * @summary Compares every simulating primitive's world Z coordinate and vertical velocity against the world's KillZ threshold to catch level fallthroughs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for KillZ fallthrough audit.");
}

float64 KillZ = -10000.0;
// Use default world KillZ baseline (-10000.0 cm) when WorldSettings is not queried directly.
float64 WarningZ = KillZ + 2000.0;

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedBodies = 0;
int32 FallingOutCount = 0;
FJsonArray FallingBodies;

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

		AuditedBodies++;
		FVector Loc = Prim.GetWorldLocation();
		FVector Vel = Prim.GetPhysicsLinearVelocity();

		if (Loc.Z <= WarningZ && Vel.Z < -100.0)
		{
			FallingOutCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetNumberField("worldZ", Loc.Z);
			Item.SetNumberField("verticalVelocityCmS", Vel.Z);
			Item.SetNumberField("distanceToKillZ", Loc.Z - KillZ);
			FallingBodies.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("killZ", KillZ);
Report.SetNumberField("auditedBodies", AuditedBodies);
Report.SetNumberField("fallingOutCount", FallingOutCount);
Report.SetArrayField("fallingBodies", FallingBodies);

if (FallingOutCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} simulating bodies falling toward KillZ ({}).", FallingOutCount, KillZ);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} simulating bodies; none are falling toward KillZ.", AuditedBodies);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
