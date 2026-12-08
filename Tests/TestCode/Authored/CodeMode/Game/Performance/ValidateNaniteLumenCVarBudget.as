/**
 * @version v1
 * @summary Audit runtime Nanite and Lumen console variables to verify active global illumination and geometry scalability settings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Profiling
 *
 * validate-nanite-lumen-c-var-budget
 */
/**
 * @begin validate-nanite-lumen-c-var-budget
 * @summary Inspects Nanite and Lumen FConsoleVariable flags and highlights expensive high-end rendering modes active at runtime.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Nanite and Lumen CVar budget audit.");
}

FConsoleVariable NaniteEnabledCVar("r.Nanite", 0);
FConsoleVariable NaniteMaxPixelsCVar("r.Nanite.MaxPixelsPerEdge", 0.0f);
FConsoleVariable GiMethodCVar("r.DynamicGlobalIlluminationMethod", 0);
FConsoleVariable ReflectionMethodCVar("r.ReflectionMethod", 0);
FConsoleVariable LumenHardwareRtCVar("r.Lumen.HardwareRayTracing", 0);

int32 NaniteEnabled = NaniteEnabledCVar.GetInt();
float32 MaxPixelsPerEdge = NaniteMaxPixelsCVar.GetFloat();
int32 GiMethod = GiMethodCVar.GetInt();
int32 ReflectionMethod = ReflectionMethodCVar.GetInt();
int32 HardwareRt = LumenHardwareRtCVar.GetInt();

FJsonArray Notes;
if (NaniteEnabled == 1 && MaxPixelsPerEdge < 1.0f)
{
	Notes.AddString("Nanite MaxPixelsPerEdge is sub-pixel, increasing rasterizer workload.");
}
if (GiMethod == 1 && HardwareRt == 1)
{
	Notes.AddString("Lumen GI with Hardware Ray Tracing is active.");
}
if (ReflectionMethod == 1)
{
	Notes.AddString("Lumen Reflections are enabled.");
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("naniteEnabled", NaniteEnabled);
Report.SetNumberField("naniteMaxPixelsPerEdge", MaxPixelsPerEdge);
Report.SetNumberField("dynamicGiMethod", GiMethod);
Report.SetNumberField("reflectionMethod", ReflectionMethod);
Report.SetNumberField("lumenHardwareRayTracing", HardwareRt);
Report.SetArrayField("scalabilityNotes", Notes);

UE_LOGFMT(LogAngelscript, Log, "Nanite/Lumen CVar audit: Nanite={}, MaxPx={}, GI={}, Refl={}, HWRT={}.", NaniteEnabled, MaxPixelsPerEdge, GiMethod, ReflectionMethod, HardwareRt);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
