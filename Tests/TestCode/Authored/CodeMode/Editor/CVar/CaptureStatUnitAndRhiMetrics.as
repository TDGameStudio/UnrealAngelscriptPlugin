/**
 * @version v1
 * @summary Captures stat unit and stat rhi console output via ExecAndCapture, parses thread timings, and classifies whether the frame is CPU or GPU bound.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-stat-unit-and-rhi-metrics
 */
/**
 * @begin capture-stat-unit-and-rhi-metrics
 * @summary Executes stat unit and stat rhi via Console::ExecAndCapture, extracts Frame/Game/Draw/GPU metrics, and diagnoses the primary bottleneck.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for stat unit capture.");
}

FString UnitRaw = Console::ExecAndCapture(World, "stat unit -dump");
FString RhiRaw = Console::ExecAndCapture(World, "stat rhi -dump");

TArray<FString> UnitLines;
UnitRaw.ParseIntoArrayLines(UnitLines, true);

float32 FrameMs = 0.0f;
float32 GameMs = 0.0f;
float32 DrawMs = 0.0f;
float32 GpuMs = 0.0f;

for (int32 Index = 0; Index < UnitLines.Num(); ++Index)
{
	FString Line = UnitLines[Index].TrimStartAndEnd();
	if (Line.StartsWith("Frame"))
	{
		FrameMs = String::Conv_StringToDouble(Line.Mid(Line.Find(":") + 1).TrimStartAndEnd());
	}
	else if (Line.StartsWith("Game"))
	{
		GameMs = String::Conv_StringToDouble(Line.Mid(Line.Find(":") + 1).TrimStartAndEnd());
	}
	else if (Line.StartsWith("Draw"))
	{
		DrawMs = String::Conv_StringToDouble(Line.Mid(Line.Find(":") + 1).TrimStartAndEnd());
	}
	else if (Line.StartsWith("GPU"))
	{
		GpuMs = String::Conv_StringToDouble(Line.Mid(Line.Find(":") + 1).TrimStartAndEnd());
	}
}

FString Bottleneck = "Balanced";
if (GpuMs >= GameMs && GpuMs >= DrawMs && GpuMs > 16.6f)
{
	Bottleneck = "GPU";
}
else if (GameMs >= DrawMs && GameMs > 16.6f)
{
	Bottleneck = "GameThread";
}
else if (DrawMs > 16.6f)
{
	Bottleneck = "RenderThread";
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("frameMs", FrameMs);
Report.SetNumberField("gameMs", GameMs);
Report.SetNumberField("drawMs", DrawMs);
Report.SetNumberField("gpuMs", GpuMs);
Report.SetStringField("bottleneck", Bottleneck);
Report.SetNumberField("rhiLineCount", RhiRaw.Len());

UE_LOGFMT(LogAngelscript, Log, "Captured stat unit for {}: Frame={}ms, Game={}ms, Draw={}ms, GPU={}ms ({}).", World.GetName(), FrameMs, GameMs, DrawMs, GpuMs, Bottleneck);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
