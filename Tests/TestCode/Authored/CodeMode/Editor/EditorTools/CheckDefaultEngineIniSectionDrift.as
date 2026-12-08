/**
 * @version v1
 * @summary Audits critical RendererSettings and GarbageCollectionSettings keys in DefaultEngine.ini via GConfig against project baseline invariants.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-default-engine-ini-section-drift
 */
/**
 * @begin check-default-engine-ini-section-drift
 * @summary Reads DefaultEngine.ini renderer and GC configuration keys via GConfig and flags missing or out-of-policy settings.
 * @topic CodeMode
 */
FString RendererSection = "/Script/Engine.RendererSettings";
FString GcSection = "/Script/Engine.GarbageCollectionSettings";

bool bGenerateMeshDf = false;
bool bHasMeshDf = Config::GetBool(RendererSection, "r.GenerateMeshDistanceFields", bGenerateMeshDf, "DefaultEngine.ini");

bool bSupportHardwareRt = false;
bool bHasHrt = Config::GetBool(RendererSection, "r.RayTracing", bSupportHardwareRt, "DefaultEngine.ini");

int32 DefaultAaMethod = -1;
bool bHasAa = Config::GetInt(RendererSection, "r.AntiAliasingMethod", DefaultAaMethod, "DefaultEngine.ini");

float32 GcIntervalSec = -1.0f;
bool bHasGcInterval = Config::GetFloat(GcSection, "gc.TimeBetweenPurgingPendingKillObjects", GcIntervalSec, "DefaultEngine.ini");

FJsonArray Findings;
if (!bHasMeshDf || !bGenerateMeshDf)
{
	Findings.AddString("r.GenerateMeshDistanceFields is missing or false in DefaultEngine.ini.");
}
if (bHasGcInterval && GcIntervalSec > 61.0f)
{
	Findings.AddString(FString::Format("gc.TimeBetweenPurgingPendingKillObjects is high ({}s); memory spikes may accumulate.", GcIntervalSec));
}
if (bHasAa && DefaultAaMethod < 2)
{
	Findings.AddString(FString::Format("r.AntiAliasingMethod={}; TSR or TAA is recommended for UE5 Lumen/Nanite scenes.", DefaultAaMethod));
}

FJsonObject Report;
Report.SetBoolField("passed", Findings.Num() == 0);
Report.SetBoolField("generateMeshDistanceFields", bGenerateMeshDf);
Report.SetBoolField("hardwareRayTracing", bSupportHardwareRt);
Report.SetNumberField("antiAliasingMethod", DefaultAaMethod);
Report.SetNumberField("gcPurgeIntervalSec", GcIntervalSec);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited DefaultEngine.ini invariants: {} findings.", Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
