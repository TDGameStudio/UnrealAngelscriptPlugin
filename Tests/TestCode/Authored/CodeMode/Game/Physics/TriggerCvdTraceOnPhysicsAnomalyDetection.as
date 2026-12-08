/**
 * @version v1
 * @summary Automatically starts or stops FChaosVisualDebuggerTrace recording when runtime Chaos solver anomalies trip safety thresholds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 * @topic Cap:RuntimeDeepDebug
 *
 * trigger-cvd-trace-on-physics-anomaly-detection
 */
/**
 * @begin trigger-cvd-trace-on-physics-anomaly-detection
 * @summary Evaluates live Chaos solver contact counts and peak rigid body velocities, triggering FChaosVisualDebuggerTrace recording when thresholds are breached.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Visual Debugger anomaly trigger.");
}

Chaos::FPBDRigidsSolver Solver = World.GetPhysicsScene().GetSolver();
int32 ActiveContacts = Solver.GetEvolution().GetCollisionConstraints().NumConstraints();
int32 ActiveParticles = Solver.GetEvolution().GetParticles().GetActiveParticlesView().Num();

float64 PeakSpeedCmS = 0.0;
TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);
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
		if (Prim != nullptr && Prim.IsSimulatingPhysics())
		{
			float64 Speed = Prim.GetPhysicsLinearVelocity().Size();
			if (Speed > PeakSpeedCmS)
			{
				PeakSpeedCmS = Speed;
			}
		}
	}
}

bool bAnomalyDetected = ActiveContacts > 3500 || ActiveParticles > 600 || PeakSpeedCmS > 6000.0;
bool bWasTracing = FChaosVisualDebuggerTrace::IsTracing();
FString TraceAction = "NoChange";
FString TraceFileName = "";

if (bAnomalyDetected && !bWasTracing)
{
	TArray<FString> TraceArgs;
	TraceArgs.Add("ToFile");
	TraceFileName = FString::Format("CVD_Anomaly_{}_{}", World.GetName(), Solver.GetCurrentFrame());
	FChaosVisualDebuggerTrace::StartRecording(TraceArgs, TraceFileName);
	TraceAction = "StartedRecording";
}
else if (!bAnomalyDetected && bWasTracing && CodeMode::SessionHas("AutoCvdStarted"))
{
	FChaosVisualDebuggerTrace::StopRecording();
	CodeMode::SessionSet("AutoCvdStarted", "false");
	TraceAction = "StoppedRecording";
}

if (TraceAction == "StartedRecording")
{
	CodeMode::SessionSet("AutoCvdStarted", "true");
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("activeContacts", ActiveContacts);
Report.SetNumberField("activeParticles", ActiveParticles);
Report.SetNumberField("peakSpeedCmS", PeakSpeedCmS);
Report.SetBoolField("anomalyDetected", bAnomalyDetected);
Report.SetStringField("cvdTraceAction", TraceAction);
Report.SetStringField("traceFileName", TraceFileName);
Report.SetBoolField("cvdNowTracing", FChaosVisualDebuggerTrace::IsTracing());

if (bAnomalyDetected)
{
	UE_LOGFMT(LogAngelscript, Warning, "Physics anomaly detected (contacts={}, peakSpeed={}); CVD action: {}.", ActiveContacts, PeakSpeedCmS, TraceAction);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No physics anomaly detected; CVD trace state: {}.", TraceAction);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
