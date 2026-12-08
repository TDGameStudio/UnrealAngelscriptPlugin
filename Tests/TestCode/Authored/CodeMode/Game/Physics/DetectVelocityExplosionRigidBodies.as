/**
 * @version v1
 * @summary Detects simulating rigid bodies with extreme linear or angular velocities that indicate a physics explosion.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * detect-velocity-explosion-rigid-bodies
 */
/**
 * @begin detect-velocity-explosion-rigid-bodies
 * @summary Scans all simulating primitive components for linear speeds above 5000 cm/s or angular speeds above 50 rad/s and reports the worst offenders.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for physics velocity inspection.");
}

float64 LinearThresholdCmPerSec = 5000.0;
float64 AngularThresholdRadPerSec = 50.0;

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 SimulatingCount = 0;
int32 ExplodingCount = 0;
float64 PeakLinearSpeed = 0.0;
float64 PeakAngularSpeed = 0.0;
FJsonArray Offenders;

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
		FVector LinVel = Prim.GetPhysicsLinearVelocity();
		FVector AngVel = Prim.GetPhysicsAngularVelocityInDegrees();
		float64 LinSpeed = LinVel.Size();
		float64 AngSpeed = AngVel.Size();

		if (LinSpeed > PeakLinearSpeed)
		{
			PeakLinearSpeed = LinSpeed;
		}
		if (AngSpeed > PeakAngularSpeed)
		{
			PeakAngularSpeed = AngSpeed;
		}

		if (LinSpeed >= LinearThresholdCmPerSec || AngSpeed >= AngularThresholdRadPerSec)
		{
			ExplodingCount++;
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Entry.SetNumberField("linearSpeedCmS", LinSpeed);
			Entry.SetNumberField("angularSpeedRadS", AngSpeed);
			Entry.SetNumberField("massKg", Prim.GetMass());
			Offenders.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("simulatingBodies", SimulatingCount);
Report.SetNumberField("explodingBodies", ExplodingCount);
Report.SetNumberField("peakLinearSpeedCmS", PeakLinearSpeed);
Report.SetNumberField("peakAngularSpeedRadS", PeakAngularSpeed);
Report.SetArrayField("offenders", Offenders);

if (ExplodingCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} simulating bodies exceeding velocity explosion thresholds.", ExplodingCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} simulating bodies; no velocity explosions detected.", SimulatingCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
