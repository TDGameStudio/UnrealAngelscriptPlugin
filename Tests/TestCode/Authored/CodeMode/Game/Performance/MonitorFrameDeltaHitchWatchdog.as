/**
 * @version v1
 * @summary Monitor runtime frame delta time against hitch thresholds and maintain rolling peak hitch telemetry in CodeMode session state.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Profiling
 *
 * monitor-frame-delta-hitch-watchdog
 */
/**
 * @begin monitor-frame-delta-hitch-watchdog
 * @summary Samples World.GetDeltaSeconds(), tracks session-persistent peak frame delta and hitch count, and captures active ticking context on spikes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for frame delta hitch watchdog.");
}

float32 DeltaMs = World.GetDeltaSeconds() * 1000.0f;
float32 SoftHitchThresholdMs = 33.33f;
float32 SevereHitchThresholdMs = 50.0f;

float32 PrevPeakMs = 0.0f;
if (CodeMode::SessionHas("HitchWatchdog.PeakMs"))
{
	FJsonObject PeakObj;
	PeakObj.LoadFromString("{\"v\":" + CodeMode::SessionGet("HitchWatchdog.PeakMs") + "}");
	PrevPeakMs = float32(PeakObj.GetNumberField("v"));
}

int32 HitchCount = 0;
if (CodeMode::SessionHas("HitchWatchdog.HitchCount"))
{
	FJsonObject HitchObj;
	HitchObj.LoadFromString("{\"v\":" + CodeMode::SessionGet("HitchWatchdog.HitchCount") + "}");
	HitchCount = int32(HitchObj.GetNumberField("v"));
}

bool bIsSoftHitch = DeltaMs >= SoftHitchThresholdMs;
bool bIsSevereHitch = DeltaMs >= SevereHitchThresholdMs;
if (bIsSoftHitch)
{
	HitchCount += 1;
}

float32 NewPeakMs = DeltaMs > PrevPeakMs ? DeltaMs : PrevPeakMs;
CodeMode::SessionSet("HitchWatchdog.PeakMs", FString::Format("{}", NewPeakMs));
CodeMode::SessionSet("HitchWatchdog.HitchCount", FString::Format("{}", HitchCount));

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);
int32 ActiveTickingActors = 0;
for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	if (Actors[Idx] != nullptr && Actors[Idx].IsActorTickEnabled())
	{
		ActiveTickingActors += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("worldTimeSeconds", World.GetTimeSeconds());
Report.SetNumberField("currentDeltaMs", DeltaMs);
Report.SetNumberField("sessionPeakDeltaMs", NewPeakMs);
Report.SetNumberField("sessionHitchCount", HitchCount);
Report.SetBoolField("softHitchTriggered", bIsSoftHitch);
Report.SetBoolField("severeHitchTriggered", bIsSevereHitch);
Report.SetNumberField("activeTickingActors", ActiveTickingActors);

if (bIsSevereHitch)
{
	UE_LOGFMT(LogAngelscript, Warning, "Severe frame hitch detected: {} ms (session peak {} ms, {} ticking actors).", DeltaMs, NewPeakMs, ActiveTickingActors);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Frame hitch watchdog: {} ms current, {} ms peak, {} total hitches.", DeltaMs, NewPeakMs, HitchCount);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
