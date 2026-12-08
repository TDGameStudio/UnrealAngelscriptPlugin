/**
 * @version v1
 * @summary Dynamically tune Nanite MaxPixelsPerEdge and visible cluster budget console variables based on current runtime frame delta.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeCVar
 *
 * tune-nanite-max-pixels-per-edge-runtime-budget
 */
/**
 * @begin tune-nanite-max-pixels-per-edge-runtime-budget
 * @summary Evaluates live UWorld frame time and adjusts r.Nanite.MaxPixelsPerEdge with reversible session snapshots for GPU relief.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Nanite runtime CVar tuning.");
}

float32 FrameMs = World.GetDeltaSeconds() * 1000.0f;
FConsoleVariable MaxPixelsCvar("r.Nanite.MaxPixelsPerEdge", 0.0f);
FConsoleVariable MaxClustersCvar("r.Nanite.MaxVisibleClusters", 0);

float32 PrevMaxPixels = MaxPixelsCvar.GetFloat();
int32 PrevMaxClusters = MaxClustersCvar.GetInt();

if (!CodeMode::SessionHas("nanite_orig_max_pixels_per_edge"))
{
	CodeMode::SessionSet("nanite_orig_max_pixels_per_edge", FString::Format("{}", PrevMaxPixels));
	CodeMode::SessionSet("nanite_orig_max_visible_clusters", FString::Format("{}", PrevMaxClusters));
}

float32 TargetMaxPixels = PrevMaxPixels;
int32 TargetMaxClusters = PrevMaxClusters;
FString ActionTaken = "unchanged";

if (FrameMs > 22.0f)
{
	TargetMaxPixels = 2.0f;
	TargetMaxClusters = 2097152;
	ActionTaken = "relaxed_for_heavy_frame";
}
else if (FrameMs > 16.67f)
{
	TargetMaxPixels = 1.5f;
	TargetMaxClusters = 3145728;
	ActionTaken = "relaxed_moderate";
}
else if (FrameMs < 11.0f && PrevMaxPixels > 1.0f)
{
	TargetMaxPixels = 1.0f;
	TargetMaxClusters = 4194304;
	ActionTaken = "restored_high_quality";
}

if (ActionTaken != "unchanged")
{
	MaxPixelsCvar.SetFloat(TargetMaxPixels);
	MaxClustersCvar.SetInt(TargetMaxClusters);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("frameTimeMs", FrameMs);
Report.SetStringField("actionTaken", ActionTaken);
Report.SetNumberField("previousMaxPixelsPerEdge", PrevMaxPixels);
Report.SetNumberField("appliedMaxPixelsPerEdge", TargetMaxPixels);
Report.SetNumberField("previousMaxVisibleClusters", PrevMaxClusters);
Report.SetNumberField("appliedMaxVisibleClusters", TargetMaxClusters);
Report.SetBoolField("originalSavedInSession", CodeMode::SessionHas("nanite_orig_max_pixels_per_edge"));

UE_LOGFMT(LogAngelscript, Log, "Nanite CVar tuning ({}): frame={}ms, MaxPixelsPerEdge {} -> {}.", ActionTaken, FrameMs, PrevMaxPixels, TargetMaxPixels);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
