/**
 * @summary Registers, samples, and tears down a non-blocking AngelscriptToolset Logpoint with bounded hit telemetry.
 * @topic CodeMode, GameHost, Shared, Introspection, CodeModeBind, Status:PendingBind, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ToolsetDiagnostics
 */

/**
 * @begin sample-non-blocking-logpoint-hit-counters
 * @summary Configures a bounded non-blocking logpoint via AngelscriptToolset, reads sampled hit records, and removes the probe cleanly.
 * @topic CodeMode
 */
FString TargetScriptFile = "Script/Gameplay/Combat/DamageResolver.as";
int32 TargetLine = 42;
int32 MaxSamples = 16;

int32 LogpointId = AngelscriptToolset::AddLogpoint(TargetScriptFile, TargetLine, "DamageResolver hit", MaxSamples);
bool bRegistered = LogpointId > 0;

TArray<FAngelscriptLogpointSample> Samples;
if (bRegistered)
{
	AngelscriptToolset::ReadLogpointSamples(LogpointId, Samples);
}

FJsonArray SampleEntries;
for (int32 Index = 0; Index < Samples.Num(); ++Index)
{
	FJsonObject Entry;
	Entry.SetNumberField("hitIndex", Index);
	Entry.SetNumberField("frameNumber", Samples[Index].FrameNumber);
	Entry.SetStringField("message", Samples[Index].Message);
	SampleEntries.AddObject(Entry);
}

bool bRemoved = false;
if (bRegistered)
{
	bRemoved = AngelscriptToolset::RemoveLogpoint(LogpointId);
}

FJsonObject Report;
Report.SetStringField("scriptFile", TargetScriptFile);
Report.SetNumberField("lineNumber", TargetLine);
Report.SetBoolField("registered", bRegistered);
Report.SetBoolField("removed", bRemoved);
Report.SetNumberField("sampleCount", Samples.Num());
Report.SetArrayField("samples", SampleEntries);

UE_LOGFMT(LogAngelscript, Log, "Logpoint lifecycle complete for {}:{} (registered={}, samples={}, removed={}).", TargetScriptFile, TargetLine, bRegistered, Samples.Num(), bRemoved);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
