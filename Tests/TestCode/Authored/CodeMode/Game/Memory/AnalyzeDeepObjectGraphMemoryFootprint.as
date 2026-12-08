/**
 * @version v1
 * @summary Analyze deep UObject reference graph memory footprints on the active UWorld and UGameInstance using FObjectMemoryAnalyzer.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * analyze-deep-object-graph-memory-footprint
 */
/**
 * @begin analyze-deep-object-graph-memory-footprint
 * @summary Runs FObjectMemoryAnalyzer against the current UWorld, aggregating exclusive and inclusive bytes per referenced object class.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for deep object memory graph analysis.");
}

TArray<FString> ResultClasses;
TArray<int64> ExclusiveBytesList;
TArray<int64> InclusiveBytesList;
FObjectMemoryAnalyzer::AnalyzeObjectTree(World, ResultClasses, ExclusiveBytesList, InclusiveBytesList);

int64 TotalExclusiveBytes = 0;
int64 MaxInclusiveBytes = 0;
FJsonArray TopConsumers;

for (int32 i = 0; i < ResultClasses.Num(); ++i)
{
	int64 Excl = i < ExclusiveBytesList.Num() ? ExclusiveBytesList[i] : 0;
	int64 Incl = i < InclusiveBytesList.Num() ? InclusiveBytesList[i] : 0;
	TotalExclusiveBytes += Excl;
	if (Incl > MaxInclusiveBytes)
	{
		MaxInclusiveBytes = Incl;
	}

	if (TopConsumers.Num() < 25)
	{
		FJsonObject Row;
		Row.SetStringField("className", ResultClasses[i]);
		Row.SetNumberField("exclusiveMB", float(Excl) / (1024.0f * 1024.0f));
		Row.SetNumberField("inclusiveMB", float(Incl) / (1024.0f * 1024.0f));
		TopConsumers.AddObject(Row);
	}
}

float TotalExclMB = float(TotalExclusiveBytes) / (1024.0f * 1024.0f);
float MaxInclMB = float(MaxInclusiveBytes) / (1024.0f * 1024.0f);

FJsonObject Report;
Report.SetStringField("rootWorld", World.GetName());
Report.SetNumberField("analyzedClasses", ResultClasses.Num());
Report.SetNumberField("totalExclusiveMB", TotalExclMB);
Report.SetNumberField("peakInclusiveMB", MaxInclMB);
Report.SetArrayField("topConsumers", TopConsumers);

UE_LOGFMT(LogAngelscript, Log, "FObjectMemoryAnalyzer on {}: {} MB total exclusive across {} classes (peak inclusive {} MB).", World.GetName(), TotalExclMB, ResultClasses.Num(), MaxInclMB);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
