/**
 * @version v1
 * @summary Captures ListTextures output via ExecAndCapture to identify oversized non-streaming textures and streaming pool overcommit.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-texture-pool-and-streaming-report
 */
/**
 * @begin capture-texture-pool-and-streaming-report
 * @summary Runs ListTextures via Console::ExecAndCapture and flags non-streaming textures consuming more than 4 MB of VRAM.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for texture pool audit.");
}

FString RawTextures = Console::ExecAndCapture(World, "ListTextures -alphasort");
TArray<FString> Lines;
RawTextures.ParseIntoArrayLines(Lines, true);

FJsonArray NonStreamingOffenders;
int32 TotalParsedTextures = 0;
float32 NonStreamingTotalKb = 0.0f;

for (int32 Index = 0; Index < Lines.Num(); ++Index)
{
	FString Line = Lines[Index].TrimStartAndEnd();
	if (!Line.Contains(","))
	{
		continue;
	}

	TArray<FString> Columns;
	Line.ParseIntoArray(Columns, ",", true);
	if (Columns.Num() < 7)
	{
		continue;
	}

	TotalParsedTextures += 1;
	FString StreamingFlag = Columns[5].TrimStartAndEnd();
	float32 CurrentKb = float32(String::Conv_StringToDouble(Columns[3].TrimStartAndEnd()));
	FString AssetPath = Columns[Columns.Num() - 1].TrimStartAndEnd();

	if (StreamingFlag == "NO" && CurrentKb >= 4096.0f)
	{
		NonStreamingTotalKb += CurrentKb;
		FJsonObject Item;
		Item.SetStringField("asset", AssetPath);
		Item.SetNumberField("currentKb", CurrentKb);
		Item.SetStringField("streaming", StreamingFlag);
		NonStreamingOffenders.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalTexturesParsed", TotalParsedTextures);
Report.SetNumberField("largeNonStreamingCount", NonStreamingOffenders.Num());
Report.SetNumberField("largeNonStreamingMb", NonStreamingTotalKb / 1024.0f);
Report.SetArrayField("offenders", NonStreamingOffenders);

UE_LOGFMT(LogAngelscript, Log, "Parsed {} textures from ListTextures; {} non-streaming textures exceed 4 MB.", TotalParsedTextures, NonStreamingOffenders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
