/**
 * @version v1
 * @summary Cross-checks interdependent UE5 Nanite, Lumen, Virtual Shadow Maps, and Hardware Ray Tracing CVars for silent feature incompatibilities.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * probe-nanite-and-lumen-cvar-consistency
 */
/**
 * @begin probe-nanite-and-lumen-cvar-consistency
 * @summary Reads coupled UE5 rendering CVars via IConsoleManager and reports conflicting toggles that silently degrade Lumen or Nanite.
 * @topic CodeMode
 */
FConsoleVariableInfo NaniteInfo;
FConsoleVariableInfo VsmInfo;
FConsoleVariableInfo LumenGiInfo;
FConsoleVariableInfo LumenHrtInfo;
FConsoleVariableInfo RayTracingInfo;
FConsoleVariableInfo MeshDfInfo;

bool bHasNanite = Console::FindCVar("r.Nanite", NaniteInfo);
bool bHasVsm = Console::FindCVar("r.Shadow.Virtual.Enable", VsmInfo);
bool bHasLumen = Console::FindCVar("r.Lumen.DiffuseIndirect.Allow", LumenGiInfo);
bool bHasLumenHrt = Console::FindCVar("r.Lumen.HardwareRayTracing", LumenHrtInfo);
bool bHasRt = Console::FindCVar("r.RayTracing", RayTracingInfo);
bool bHasDf = Console::FindCVar("r.GenerateMeshDistanceFields", MeshDfInfo);

FJsonArray Findings;

if (bHasNanite && bHasVsm && NaniteInfo.IntValue == 1 && VsmInfo.IntValue == 0)
{
	Findings.AddString("Nanite is enabled while Virtual Shadow Maps (r.Shadow.Virtual.Enable) are disabled; shadow cost will spike on dense meshes.");
}

if (bHasLumenHrt && bHasRt && LumenHrtInfo.IntValue == 1 && RayTracingInfo.IntValue == 0)
{
	Findings.AddString("r.Lumen.HardwareRayTracing is 1 but r.RayTracing is 0; Lumen silently falls back to software ray tracing.");
}

if (bHasLumen && bHasLumenHrt && bHasDf && LumenGiInfo.IntValue == 1 && LumenHrtInfo.IntValue == 0 && MeshDfInfo.IntValue == 0)
{
	Findings.AddString("Software Lumen is active while r.GenerateMeshDistanceFields is 0; global illumination traces will miss static geometry.");
}

FJsonObject State;
State.SetNumberField("nanite", bHasNanite ? NaniteInfo.IntValue : -1);
State.SetNumberField("vsm", bHasVsm ? VsmInfo.IntValue : -1);
State.SetNumberField("lumenGi", bHasLumen ? LumenGiInfo.IntValue : -1);
State.SetNumberField("lumenHrt", bHasLumenHrt ? LumenHrtInfo.IntValue : -1);
State.SetNumberField("rayTracing", bHasRt ? RayTracingInfo.IntValue : -1);
State.SetNumberField("meshDistanceFields", bHasDf ? MeshDfInfo.IntValue : -1);

FJsonObject Report;
Report.SetBoolField("consistent", Findings.Num() == 0);
Report.SetObjectField("state", State);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Probed Nanite/Lumen CVar matrix and detected {} consistency warnings.", Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
