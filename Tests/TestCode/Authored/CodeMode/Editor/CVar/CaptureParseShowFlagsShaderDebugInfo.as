/**
 * @version v1
 * @summary Audits viewport ShowFlag console variables and r.DumpShaderDebugInfo settings to detect accidental debug flags slowing Editor rendering.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-and-parse-show-flags-and-shader-debug-info
 */
/**
 * @begin capture-and-parse-show-flags-and-shader-debug-info
 * @summary Queries ShowFlag.* overrides and r.DumpShaderDebugInfo state via Console::FindCVar and ExecAndCapture to flag debug traps.
 * @topic CodeMode
 */
TArray<FString> DiagnosticShowFlags;
DiagnosticShowFlags.Add("ShowFlag.Wireframe");
DiagnosticShowFlags.Add("ShowFlag.Collision");
DiagnosticShowFlags.Add("ShowFlag.Bounds");
DiagnosticShowFlags.Add("ShowFlag.ShaderComplexity");
DiagnosticShowFlags.Add("ShowFlag.LumenOverview");
DiagnosticShowFlags.Add("ShowFlag.NaniteMeshes");

FJsonArray ShowFlagStates;
int32 ActiveDebugFlagCount = 0;

for (int32 Idx = 0; Idx < DiagnosticShowFlags.Num(); ++Idx)
{
	FString FlagName = DiagnosticShowFlags[Idx];
	FString CaptureOut;
	Console::ExecAndCapture(FlagName, CaptureOut);
	FString Trimmed = CaptureOut.TrimStartAndEnd();

	bool bIsNonDefault = Trimmed.Contains("= 1") || Trimmed.Contains("= 2");
	if (bIsNonDefault)
	{
		ActiveDebugFlagCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("flag", FlagName);
	Entry.SetStringField("output", Trimmed);
	Entry.SetBoolField("activeDebugOverride", bIsNonDefault);
	ShowFlagStates.AddObject(Entry);
}

FConsoleVariableInfo ShaderDumpInfo;
bool bHasShaderDump = Console::FindCVar("r.DumpShaderDebugInfo", ShaderDumpInfo);
bool bShaderDumpEnabled = bHasShaderDump && ShaderDumpInfo.StringValue != "0";
if (bShaderDumpEnabled)
{
	Warning(f"r.DumpShaderDebugInfo is enabled ({ShaderDumpInfo.StringValue}); shader compilation disk I/O will degrade.");
}

FJsonObject Report;
Report.SetNumberField("activeDebugShowFlagCount", ActiveDebugFlagCount);
Report.SetBoolField("shaderDebugDumpEnabled", bShaderDumpEnabled);
Report.SetStringField("shaderDebugDumpValue", bHasShaderDump ? ShaderDumpInfo.StringValue : "unregistered");
Report.SetArrayField("showFlags", ShowFlagStates);

Log(f"Inspected {DiagnosticShowFlags.Num()} ShowFlags ({ActiveDebugFlagCount} active) and r.DumpShaderDebugInfo={bShaderDumpEnabled}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
