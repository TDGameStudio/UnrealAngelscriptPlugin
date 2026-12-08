/**
 * @version v1
 * @summary Audits UPhysicsSettings async physics tick and substepping parameters against live frame delta times to detect substep starvation.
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
 * check-chaos-async-physics-tick-config
 */
/**
 * @begin check-chaos-async-physics-tick-config
 * @summary Reads UPhysicsSettings::Get() substepping and async fixed-step configuration and compares them against the active world's frame delta time.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for UPhysicsSettings substep audit.");
}

UPhysicsSettings Settings = UPhysicsSettings::Get();
if (Settings == nullptr)
{
	Throw("UPhysicsSettings::Get() returned nullptr.");
}

float64 FrameDt = World.GetDeltaSeconds();
bool bSubstepping = Settings.bSubstepping;
float64 MaxSubstepDt = Settings.MaxSubstepDeltaTime;
int32 MaxSubsteps = Settings.MaxSubsteps;
bool bAsyncTick = Settings.bTickPhysicsAsync;
float64 AsyncStepSize = Settings.AsyncFixedTimeStepSize;
float64 MaxPhysicsDt = Settings.MaxPhysicsDeltaTime;

float64 RequiredSubsteps = (bSubstepping && MaxSubstepDt > 0.0) ? FMath::CeilToDouble(FMath::Min(FrameDt, MaxPhysicsDt) / MaxSubstepDt) : 1.0;
bool bSubstepStarved = bSubstepping && RequiredSubsteps > float64(MaxSubsteps);
bool bAsyncStepTooCoarse = bAsyncTick && AsyncStepSize > 0.0334;

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("frameDeltaSeconds", FrameDt);
Report.SetBoolField("substeppingEnabled", bSubstepping);
Report.SetNumberField("maxSubstepDeltaTime", MaxSubstepDt);
Report.SetNumberField("maxSubsteps", MaxSubsteps);
Report.SetBoolField("asyncPhysicsTickEnabled", bAsyncTick);
Report.SetNumberField("asyncFixedTimeStepSize", AsyncStepSize);
Report.SetNumberField("maxPhysicsDeltaTime", MaxPhysicsDt);
Report.SetNumberField("estimatedSubstepsThisFrame", RequiredSubsteps);
Report.SetBoolField("substepStarved", bSubstepStarved);
Report.SetBoolField("asyncStepTooCoarse", bAsyncStepTooCoarse);

if (bSubstepStarved || bAsyncStepTooCoarse)
{
	UE_LOGFMT(LogAngelscript, Warning, "Physics stepping risk: substepStarved={}, asyncStepTooCoarse={} at dt={}.", bSubstepStarved, bAsyncStepTooCoarse, FrameDt);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Physics stepping configuration healthy (async={}, substepping={}, dt={}).", bAsyncTick, bSubstepping, FrameDt);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
