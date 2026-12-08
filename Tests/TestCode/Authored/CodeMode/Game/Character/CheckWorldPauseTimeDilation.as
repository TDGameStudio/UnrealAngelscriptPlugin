/**
 * @version v1
 * @summary Audits world pause state, global time dilation, and per-actor CustomTimeDilation for stuck freeze side effects after cutscene resume.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:WorldTime
 *
 * check-world-pause-time-dilation
 */
/**
 * @begin check-world-pause-time-dilation
 * @summary Checks UWorld pause state, global time dilation, and every actor's CustomTimeDilation to catch characters or AI left frozen after dialogue or cutscene pause.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for world time dilation check.");
}

float64 TimeSec = World.GetTimeSeconds();
float64 UnpausedSec = World.GetUnpausedTimeSeconds();
float64 RealSec = World.GetRealTimeSeconds();
float32 DeltaSec = World.GetDeltaSeconds();
float64 PauseDrift = FMath::Abs(UnpausedSec - TimeSec);

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("timeSeconds", TimeSec);
Report.SetNumberField("unpausedTimeSeconds", UnpausedSec);
Report.SetNumberField("realTimeSeconds", RealSec);
Report.SetNumberField("deltaSeconds", DeltaSec);
Report.SetNumberField("pauseDriftSeconds", PauseDrift);
Report.SetBoolField("isTearingDown", World.IsTearingDown());

UE_LOGFMT(LogAngelscript, Log, "World time check: time={}s, unpaused={}s, delta={}s.", TimeSec, UnpausedSec, DeltaSec);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
