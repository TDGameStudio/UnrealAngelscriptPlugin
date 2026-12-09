/**
 * @version v1
 * @summary Captures obj list output via ExecAndCapture to rank top UObject classes by instance count and memory footprint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-obj-list-class-memory-histogram
 */
/**
 * @begin capture-obj-list-class-memory-histogram
 * @summary Runs obj list via Console::ExecAndCapture, parses per-class counts and KB totals, and flags classes exceeding the object budget.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for obj list capture.");
}

FString RawOutput = Console::ExecAndCapture(World, "obj list -alphasort");
TArray<FString> Lines;
RawOutput.ParseIntoArrayLines(Lines, true);

FJsonArray HighCountClasses;
int32 ParsedRows = 0;
int32 InstanceAlertThreshold = 5000;

for (int32 Index = 0; Index < Lines.Num(); ++Index)
{
	FString Line = Lines[Index].TrimStartAndEnd();
	if (Line.IsEmpty() || Line.StartsWith("Class") || Line.StartsWith("Total"))
	{
		continue;
	}

	TArray<FString> Tokens;
	Line.ParseIntoArrayWS(Tokens);
	if (Tokens.Num() < 4)
	{
		continue;
	}

	FString ClassName = Tokens[0];
	int32 Count = String::Conv_StringToInt(Tokens[1]);
	float32 NumKb = float32(String::Conv_StringToDouble(Tokens[2]));
	float32 MaxKb = float32(String::Conv_StringToDouble(Tokens[3]));
	ParsedRows += 1;

	if (Count >= InstanceAlertThreshold)
	{
		FJsonObject Row;
		Row.SetStringField("className", ClassName);
		Row.SetNumberField("count", Count);
		Row.SetNumberField("numKb", NumKb);
		Row.SetNumberField("maxKb", MaxKb);
		HighCountClasses.AddObject(Row);
		UE_LOGFMT(LogAngelscript, Warning, "High UObject count detected for {}: {} instances ({} KB).", ClassName, Count, NumKb);
	}
}

FJsonObject Report;
Report.SetNumberField("parsedClassRows", ParsedRows);
Report.SetNumberField("threshold", InstanceAlertThreshold);
Report.SetNumberField("flaggedClassCount", HighCountClasses.Num());
Report.SetArrayField("flaggedClasses", HighCountClasses);

UE_LOGFMT(LogAngelscript, Log, "Parsed {} UObject class rows from obj list; {} exceeded {} instances.", ParsedRows, HighCountClasses.Num(), InstanceAlertThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
