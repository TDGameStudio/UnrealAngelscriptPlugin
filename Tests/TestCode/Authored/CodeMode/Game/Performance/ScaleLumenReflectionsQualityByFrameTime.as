/**
 * @version v1
 * @summary Dynamically scale Lumen Reflections and Screen Probe Gather downsample factors based on runtime frame budget.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeCVar
 *
 * scale-lumen-reflections-quality-by-frame-time
 */
/**
 * @begin scale-lumen-reflections-quality-by-frame-time
 * @summary Adjusts Lumen reflection roughness cutoffs and probe gather downsampling console variables when frame time exceeds 16.67ms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dynamic Lumen quality scaling.");
}

float32 FrameMs = World.GetDeltaSeconds() * 1000.0f;
FConsoleVariable ReflDownsample("r.Lumen.Reflections.DownsampleFactor", 0);
FConsoleVariable ReflMaxRough("r.Lumen.Reflections.MaxRoughnessToTrace", 0.0f);
FConsoleVariable GatherDownsample("r.Lumen.ScreenProbeGather.DownsampleFactor", 0);

int32 OldReflDown = ReflDownsample.GetInt();
float32 OldMaxRough = ReflMaxRough.GetFloat();
int32 OldGatherDown = GatherDownsample.GetInt();

FString Tier = "high";
int32 NewReflDown = OldReflDown;
float32 NewMaxRough = OldMaxRough;
int32 NewGatherDown = OldGatherDown;

if (FrameMs > 20.0f)
{
	Tier = "performance";
	NewReflDown = 2;
	NewMaxRough = 0.25f;
	NewGatherDown = 32;
}
else if (FrameMs > 16.67f)
{
	Tier = "balanced";
	NewReflDown = 2;
	NewMaxRough = 0.4f;
	NewGatherDown = 16;
}
else
{
	Tier = "high";
	NewReflDown = 1;
	NewMaxRough = 0.55f;
	NewGatherDown = 16;
}

ReflDownsample.SetInt(NewReflDown);
ReflMaxRough.SetFloat(NewMaxRough);
GatherDownsample.SetInt(NewGatherDown);

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("frameTimeMs", FrameMs);
Report.SetStringField("selectedQualityTier", Tier);
Report.SetNumberField("reflectionsDownsampleOld", OldReflDown);
Report.SetNumberField("reflectionsDownsampleNew", NewReflDown);
Report.SetNumberField("maxRoughnessOld", OldMaxRough);
Report.SetNumberField("maxRoughnessNew", NewMaxRough);
Report.SetNumberField("probeGatherDownsampleOld", OldGatherDown);
Report.SetNumberField("probeGatherDownsampleNew", NewGatherDown);

UE_LOGFMT(LogAngelscript, Log, "Lumen dynamic quality scaling: frame={}ms -> tier={}, ReflDownsample={}, MaxRough={}.", FrameMs, Tier, NewReflDown, NewMaxRough);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
