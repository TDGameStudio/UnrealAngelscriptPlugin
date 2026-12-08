/**
 * @version v1
 * @summary Detects awake simulating rigid bodies that have near-zero velocities and are burning solver CPU due to sleep starvation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * check-awake-dynamic-physics-bodies
 */
/**
 * @begin check-awake-dynamic-physics-bodies
 * @summary Counts awake versus sleeping rigid bodies and identifies awake primitives with micro-jitter velocities below sleep thresholds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for rigid body sleep audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 TotalSimulating = 0;
int32 AwakeCount = 0;
int32 SleepingCount = 0;
int32 JitterStuckAwakeCount = 0;
FJsonArray StuckAwakeBodies;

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

		TotalSimulating++;
		if (Prim.GetPhysicsLinearVelocity().Size() > 0.1 || Prim.GetPhysicsAngularVelocityInDegrees().Size() > 0.1)
		{
			AwakeCount++;
			float64 LinSpeed = Prim.GetPhysicsLinearVelocity().Size();
			float64 AngSpeed = Prim.GetPhysicsAngularVelocityInDegrees().Size();

			if (LinSpeed < 2.0 && AngSpeed < 0.08)
			{
				JitterStuckAwakeCount++;
				FJsonObject Entry;
				Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
				Entry.SetStringField("component", FString::Format("{}", Prim.GetName()));
				Entry.SetNumberField("linearSpeedCmS", LinSpeed);
				Entry.SetNumberField("angularSpeedRadS", AngSpeed);
				StuckAwakeBodies.AddObject(Entry);
			}
		}
		else
		{
			SleepingCount++;
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalSimulating", TotalSimulating);
Report.SetNumberField("awakeCount", AwakeCount);
Report.SetNumberField("sleepingCount", SleepingCount);
Report.SetNumberField("jitterStuckAwakeCount", JitterStuckAwakeCount);
Report.SetArrayField("stuckAwakeBodies", StuckAwakeBodies);

UE_LOGFMT(LogAngelscript, Log, "Sleep audit: {} awake, {} sleeping, {} stuck-awake micro-jittering.", AwakeCount, SleepingCount, JitterStuckAwakeCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
