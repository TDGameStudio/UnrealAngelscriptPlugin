/**
 * @version v1
 * @summary Audits ModuleCache.aspack hit rate, early-cutoff savings, fallback count, and stage timings from UAngelscriptCompileToolset.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ModuleCache
 *
 * inspect-module-cache-aspack-hit-miss-stats
 */
/**
 * @begin inspect-module-cache-aspack-hit-miss-stats
 * @summary Reads FModuleCacheStats via UAngelscriptCompileToolset to compute overlay/cooked cache hit ratios and identify compile bottlenecks.
 * @topic CodeMode
 */
FAngelscriptModuleCacheStats Stats;
bool bAvailable = UAngelscriptCompileToolset::GetModuleCacheStats(Stats);

int32 TotalHits = Stats.HitFromOverlay + Stats.HitFromCookedBase;
float32 HitRatio = Stats.TotalModules > 0 ? float32(TotalHits) / float32(Stats.TotalModules) : 0.0f;
float32 TotalPhaseMs = float32(Stats.SourceHashMs + Stats.DecodeVerifyMs + Stats.CompileMs + Stats.LinkRegisterMs);

if (bAvailable && Stats.FallbackModules > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "ModuleCache.aspack reported {} fallback modules requiring full recompile.", Stats.FallbackModules);
}

FJsonObject Timings;
Timings.SetNumberField("sourceHashMs", Stats.SourceHashMs);
Timings.SetNumberField("decodeVerifyMs", Stats.DecodeVerifyMs);
Timings.SetNumberField("compileMs", Stats.CompileMs);
Timings.SetNumberField("linkRegisterMs", Stats.LinkRegisterMs);
Timings.SetNumberField("totalPhaseMs", TotalPhaseMs);

FJsonObject Report;
Report.SetBoolField("cacheStatsAvailable", bAvailable);
Report.SetNumberField("totalModules", Stats.TotalModules);
Report.SetNumberField("hitFromOverlay", Stats.HitFromOverlay);
Report.SetNumberField("hitFromCookedBase", Stats.HitFromCookedBase);
Report.SetNumberField("earlyCutoffHits", Stats.EarlyCutoffHits);
Report.SetNumberField("compiledModules", Stats.CompiledModules);
Report.SetNumberField("fallbackModules", Stats.FallbackModules);
Report.SetNumberField("writtenModules", Stats.WrittenModules);
Report.SetNumberField("hitRatio", HitRatio);
Report.SetObjectField("timings", Timings);

UE_LOGFMT(LogAngelscript, Log, "ModuleCache.aspack summary: {}/{} hits (earlyCutoff={}, compiled={}, fallbacks={}).", TotalHits, Stats.TotalModules, Stats.EarlyCutoffHits, Stats.CompiledModules, Stats.FallbackModules);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
