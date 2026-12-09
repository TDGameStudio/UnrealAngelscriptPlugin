/**
 * @version v1
 * @summary Captures stat net and net.ListNetGUIDs console output to detect saturated replication channels and elevated packet loss.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-net-stat-and-bunch-saturation
 */
/**
 * @begin capture-net-stat-and-bunch-saturation
 * @summary Executes stat net and net.ListNetGUIDs via Console::ExecAndCapture and summarizes bandwidth, packet loss, and NetGUID pressure.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for network diagnostics.");
}

ENetMode NetMode = World.GetNetMode();
FString NetStatRaw = Console::ExecAndCapture(World, "stat net -dump");
FString GuidRaw = Console::ExecAndCapture(World, "net.ListNetGUIDs");

TArray<FString> NetLines;
NetStatRaw.ParseIntoArrayLines(NetLines, true);

float32 InBytesPerSec = 0.0f;
float32 OutBytesPerSec = 0.0f;
float32 OutLossPercent = 0.0f;
int32 SaturatedLines = 0;

for (int32 Index = 0; Index < NetLines.Num(); ++Index)
{
	FString Line = NetLines[Index].TrimStartAndEnd();
	if (Line.Contains("InRate"))
	{
		InBytesPerSec = float32(String::Conv_StringToDouble(Line.Mid(Line.Find(":") + 1).TrimStartAndEnd()));
	}
	else if (Line.Contains("OutRate"))
	{
		OutBytesPerSec = float32(String::Conv_StringToDouble(Line.Mid(Line.Find(":") + 1).TrimStartAndEnd()));
	}
	else if (Line.Contains("OutLoss"))
	{
		OutLossPercent = float32(String::Conv_StringToDouble(Line.Mid(Line.Find(":") + 1).TrimStartAndEnd()));
	}
	if (Line.Contains("Saturated"))
	{
		SaturatedLines += 1;
	}
}

TArray<FString> GuidLines;
GuidRaw.ParseIntoArrayLines(GuidLines, true);

if (OutLossPercent > 1.0f || SaturatedLines > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Network health warning: OutLoss={}%, SaturatedMarkers={}.", OutLossPercent, SaturatedLines);
}

FJsonObject Report;
Report.SetBoolField("isStandalone", NetMode == ENetMode::NM_Standalone);
Report.SetNumberField("inBytesPerSec", InBytesPerSec);
Report.SetNumberField("outBytesPerSec", OutBytesPerSec);
Report.SetNumberField("outLossPercent", OutLossPercent);
Report.SetNumberField("saturatedMarkers", SaturatedLines);
Report.SetNumberField("netGuidLineCount", GuidLines.Num());

UE_LOGFMT(LogAngelscript, Log, "Captured net diagnostics: In={} B/s, Out={} B/s, NetGUID lines={}.", InBytesPerSec, OutBytesPerSec, GuidLines.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
