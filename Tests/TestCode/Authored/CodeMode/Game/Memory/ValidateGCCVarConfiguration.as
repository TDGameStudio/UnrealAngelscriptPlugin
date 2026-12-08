/**
 * @version v1
 * @summary Audit runtime garbage collection console variables against recommended production memory and hitch-prevention thresholds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ConsoleCVar
 *
 * validate-gcc-var-configuration
 */
/**
 * @begin validate-gcc-var-configuration
 * @summary Reads key gc.* FConsoleVariable values at runtime and reports misconfigured clustering, parallel GC, or purge interval settings.
 * @topic CodeMode
 */
FConsoleVariable CVarPurgeInterval("gc.TimeBetweenPurgingPendingKillObjects", 60.0f);
FConsoleVariable CVarParallelGC("gc.AllowParallelGC", 1);
FConsoleVariable CVarCreateClusters("gc.CreateGCClusters", 1);
FConsoleVariable CVarIncrementalDestroy("gc.IncrementalBeginDestroyEnabled", 1);
FConsoleVariable CVarMaxObjectsInGame("gc.MaxObjectsInGame", 2097152);

float PurgeIntervalSec = CVarPurgeInterval.GetFloat();
int32 ParallelGCEnabled = CVarParallelGC.GetInt();
int32 ClustersEnabled = CVarCreateClusters.GetInt();
int32 IncrementalDestroyEnabled = CVarIncrementalDestroy.GetInt();
int32 MaxObjectsInGame = CVarMaxObjectsInGame.GetInt();

FJsonArray Warnings;
if (PurgeIntervalSec > 120.0f)
{
	Warnings.AddString("gc.TimeBetweenPurgingPendingKillObjects exceeds 120s and may delay memory reclamation.");
}
if (ParallelGCEnabled == 0)
{
	Warnings.AddString("gc.AllowParallelGC is disabled, risking single-threaded GC mark hitches.");
}
if (ClustersEnabled == 0)
{
	Warnings.AddString("gc.CreateGCClusters is disabled, increasing GC reachability graph traversal cost.");
}
if (IncrementalDestroyEnabled == 0)
{
	Warnings.AddString("gc.IncrementalBeginDestroyEnabled is disabled, risking frame spikes during large unloads.");
}
if (MaxObjectsInGame > 0 && MaxObjectsInGame < 524288)
{
	Warnings.AddString("gc.MaxObjectsInGame is below 524288 and may exhaust UObject capacity in dense worlds.");
}

FJsonObject Report;
Report.SetNumberField("timeBetweenPurgingPendingKillObjects", PurgeIntervalSec);
Report.SetNumberField("allowParallelGC", ParallelGCEnabled);
Report.SetNumberField("createGCClusters", ClustersEnabled);
Report.SetNumberField("incrementalBeginDestroyEnabled", IncrementalDestroyEnabled);
Report.SetNumberField("maxObjectsInGame", MaxObjectsInGame);
Report.SetNumberField("warningCount", Warnings.Num());
Report.SetArrayField("warnings", Warnings);

if (Warnings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GC CVar audit raised {} configuration warnings.", Warnings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GC CVar audit passed: parallel GC, clustering, incremental destroy, and purge intervals are within production thresholds.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
