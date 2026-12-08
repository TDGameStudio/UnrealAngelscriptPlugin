/**
 * @version v1
 * @summary Audits simulating rigid bodies for NaN or non-finite linear velocities, angular velocities, and world positions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * check-nan-and-infinite-velocities
 */
/**
 * @begin check-nan-and-infinite-velocities
 * @summary Inspects all simulating primitive components for NaN or infinite velocity and transform vectors before they corrupt the Chaos broadphase.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for NaN physics audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedBodies = 0;
int32 CorruptedBodies = 0;
FJsonArray CorruptedList;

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
		FVector LinVel = Prim.GetPhysicsLinearVelocity();
		FVector AngVel = Prim.GetPhysicsAngularVelocityInDegrees();

		bool bBadLoc = Loc.ContainsNaN() || !FMath::IsFinite(Loc.X) || !FMath::IsFinite(Loc.Y) || !FMath::IsFinite(Loc.Z);
		bool bBadLin = LinVel.ContainsNaN() || !FMath::IsFinite(LinVel.X) || !FMath::IsFinite(LinVel.Y) || !FMath::IsFinite(LinVel.Z);
		bool bBadAng = AngVel.ContainsNaN() || !FMath::IsFinite(AngVel.X) || !FMath::IsFinite(AngVel.Y) || !FMath::IsFinite(AngVel.Z);

		if (bBadLoc || bBadLin || bBadAng)
		{
			CorruptedBodies++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetBoolField("invalidLocation", bBadLoc);
			Item.SetBoolField("invalidLinearVelocity", bBadLin);
			Item.SetBoolField("invalidAngularVelocity", bBadAng);
			CorruptedList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedBodies", AuditedBodies);
Report.SetNumberField("corruptedBodies", CorruptedBodies);
Report.SetArrayField("corrupted", CorruptedList);

if (CorruptedBodies > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} simulating bodies with NaN or non-finite physics state.", CorruptedBodies);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} simulating bodies have finite locations and velocities.", AuditedBodies);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
