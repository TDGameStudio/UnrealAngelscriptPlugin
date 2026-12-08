/**
 * @version v1
 * @summary Traces ECVF_SetByMask provenance across critical console variables to determine which engine layer overrode each setting.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * trace-cvar-set-by-mask-provenance
 */
/**
 * @begin trace-cvar-set-by-mask-provenance
 * @summary Decodes ECVF_SetByMask priority layers from Constructor through Code and reports provenance counts for contested CVars.
 * @topic CodeMode
 */
TArray<FString> SuspectCVars;
SuspectCVars.Add("r.ScreenPercentage");
SuspectCVars.Add("r.AntiAliasingMethod");
SuspectCVars.Add("r.Shadow.Virtual.Enable");
SuspectCVars.Add("r.Lumen.Reflections.Allow");
SuspectCVars.Add("r.Streaming.PoolSize");
SuspectCVars.Add("r.DynamicGlobalIlluminationMethod");
SuspectCVars.Add("t.MaxFPS");
SuspectCVars.Add("p.Chaos.Solver.Iterations");
SuspectCVars.Add("gc.TimeBetweenPurgingPendingKillObjects");
SuspectCVars.Add("wp.Runtime.RuntimeSpatialHashPlaceSmallActorsUsingLocation");

TMap<FString, int32> ProvenanceHistogram;
FJsonArray ProvenanceTrace;
int32 OverriddenCount = 0;

for (int32 Idx = 0; Idx < SuspectCVars.Num(); ++Idx)
{
	FString CVarName = SuspectCVars[Idx];
	FConsoleVariableInfo Info;
	if (!Console::FindCVar(CVarName, Info))
	{
		UE_LOGFMT(LogAngelscript, Warning, "CVar not found during provenance trace: {}", CVarName);
		continue;
	}

	uint32 SetByBits = Info.Flags & EConsoleVariableFlags::ECVF_SetByMask;
	FString LayerLabel = Info.PriorityName;
	if (LayerLabel.IsEmpty())
	{
		LayerLabel = "Unknown";
	}

	int32 PrevCount = 0;
	if (ProvenanceHistogram.Contains(LayerLabel))
	{
		PrevCount = ProvenanceHistogram[LayerLabel];
	}
	ProvenanceHistogram.Add(LayerLabel, PrevCount + 1);

	bool bIsDefault = (LayerLabel == "SetByConstructor");
	if (!bIsDefault)
	{
		OverriddenCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("name", Info.Name);
	Entry.SetStringField("currentValue", Info.StringValue);
	Entry.SetStringField("defaultValue", Info.DefaultStringValue);
	Entry.SetStringField("setByLayer", LayerLabel);
	Entry.SetNumberField("setByMaskHex", int32(SetByBits));
	Entry.SetBoolField("isConstructorDefault", bIsDefault);
	ProvenanceTrace.AddObject(Entry);
}

FJsonObject HistogramJson;
for (auto& __Pair : ProvenanceHistogram)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	HistogramJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("inspectedCount", ProvenanceTrace.Num());
Report.SetNumberField("overriddenCount", OverriddenCount);
Report.SetObjectField("provenanceHistogram", HistogramJson);
Report.SetArrayField("trace", ProvenanceTrace);

UE_LOGFMT(LogAngelscript, Log, "Traced ECVF_SetByMask provenance for {} CVars; {} differ from Constructor default.", ProvenanceTrace.Num(), OverriddenCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
