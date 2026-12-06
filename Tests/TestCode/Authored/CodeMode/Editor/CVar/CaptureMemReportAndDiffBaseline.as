/**
 * @version v1
 * @summary Captures memreport output via ExecAndCapture, extracts allocator totals, and diffs current physical memory against a saved baseline.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-memreport-and-diff-baseline
 */
/**
 * @begin capture-memreport-and-diff-baseline
 * @summary Runs memreport via Console::ExecAndCapture, parses used physical/virtual MB lines, and flags regressions against the stored baseline.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for memreport capture.");
}

FString MemRaw = Console::ExecAndCapture(World, "memreport");
TArray<FString> Lines;
MemRaw.ParseIntoArrayLines(Lines, true);

float32 UsedPhysicalMb = 0.0f;
float32 PeakPhysicalMb = 0.0f;
float32 UsedVirtualMb = 0.0f;
int32 SectionHeaders = 0;

for (int32 Index = 0; Index < Lines.Num(); ++Index)
{
	FString Line = Lines[Index].TrimStartAndEnd();
	if (Line.StartsWith("==="))
	{
		SectionHeaders += 1;
	}
	else if (Line.Contains("Used Physical"))
	{
		UsedPhysicalMb = float32(String::Conv_StringToDouble(Line.Mid(Line.Find(":") + 1).TrimStartAndEnd()));
	}
	else if (Line.Contains("Peak Used Physical"))
	{
		PeakPhysicalMb = float32(String::Conv_StringToDouble(Line.Mid(Line.Find(":") + 1).TrimStartAndEnd()));
	}
	else if (Line.Contains("Used Virtual"))
	{
		UsedVirtualMb = float32(String::Conv_StringToDouble(Line.Mid(Line.Find(":") + 1).TrimStartAndEnd()));
	}
}

FString BaselinePath = FPaths::ProjectSavedDir() + "AgentTemp/memreport_baseline_mb.txt";
FString BaselineText;
float32 BaselinePhysicalMb = UsedPhysicalMb;
bool bHadBaseline = FFileHelper::LoadFileToString(BaselineText, BaselinePath);
if (bHadBaseline)
{
	BaselinePhysicalMb = float32(String::Conv_StringToDouble(BaselineText.TrimStartAndEnd()));
}
else
{
	FFileHelper::SaveStringToFile(f"{UsedPhysicalMb}", BaselinePath);
}

float32 DeltaMb = UsedPhysicalMb - BaselinePhysicalMb;
bool bRegressed = bHadBaseline && DeltaMb > 128.0f;
if (bRegressed)
{
	Warning(f"Physical memory regressed by +{DeltaMb} MB over baseline ({BaselinePhysicalMb} MB -> {UsedPhysicalMb} MB).");
}

FJsonObject Report;
Report.SetNumberField("usedPhysicalMb", UsedPhysicalMb);
Report.SetNumberField("peakPhysicalMb", PeakPhysicalMb);
Report.SetNumberField("usedVirtualMb", UsedVirtualMb);
Report.SetNumberField("baselinePhysicalMb", BaselinePhysicalMb);
Report.SetNumberField("deltaPhysicalMb", DeltaMb);
Report.SetNumberField("sectionHeaders", SectionHeaders);
Report.SetBoolField("regressedOver128Mb", bRegressed);

Log(f"Captured memreport ({Lines.Num()} lines): Physical={UsedPhysicalMb} MB, Delta={DeltaMb} MB.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
