/**
 * @version v1
 * @summary Probes readiness and capability flags across Compile, Inspection, Debug, and Test AngelScript MCP toolsets.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 *
 * verify-mcp-toolset-capability-matrix
 */
/**
 * @begin verify-mcp-toolset-capability-matrix
 * @summary Queries availability metadata on all four AngelScript MCP toolsets and produces a structured capability readiness matrix.
 * @topic CodeMode
 */
bool bCompileReady = UAngelscriptCompileToolset::IsToolsetReady();
bool bInspectReady = UAngelscriptInspectionToolset::IsToolsetReady();
bool bDebugReady = UAngelscriptDebugToolset::IsToolsetReady();
bool bTestReady = UAngelscriptTestToolset::IsToolsetReady();

int32 ReadyCount = 0;
if (bCompileReady)
{
	ReadyCount += 1;
}
if (bInspectReady)
{
	ReadyCount += 1;
}
if (bDebugReady)
{
	ReadyCount += 1;
}
if (bTestReady)
{
	ReadyCount += 1;
}

if (ReadyCount < 4)
{
	UE_LOGFMT(LogAngelscript, Warning, "Only {}/4 AngelScript MCP toolsets reported ready.", ReadyCount);
}

FJsonObject Matrix;
Matrix.SetBoolField("compileToolset", bCompileReady);
Matrix.SetBoolField("inspectionToolset", bInspectReady);
Matrix.SetBoolField("debugToolset", bDebugReady);
Matrix.SetBoolField("testToolset", bTestReady);

FJsonObject Report;
Report.SetNumberField("readyToolsetCount", ReadyCount);
Report.SetNumberField("expectedToolsetCount", 4);
Report.SetBoolField("allHealthy", ReadyCount == 4);
Report.SetObjectField("matrix", Matrix);

UE_LOGFMT(LogAngelscript, Log, "MCP toolset readiness check: {}/4 toolsets online.", ReadyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
