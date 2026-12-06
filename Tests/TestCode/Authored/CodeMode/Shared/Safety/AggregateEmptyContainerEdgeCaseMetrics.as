/**
 * @version v1
 * @summary Validates safe zero-element aggregation over empty TArray, TMap, and TSet containers without division by zero.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:ContainerBoundary
 *
 * aggregate-empty-container-edge-case-metrics
 */
/**
 * @begin aggregate-empty-container-edge-case-metrics
 * @summary Iterates empty TArray, TMap, and TSet instances and guards min, max, and average calculations when counts are zero.
 * @topic CodeMode
 */
TArray<float32> EmptyFrameTimes;
TMap<FName, int32> EmptyCategoryCounts;
TSet<FName> EmptyTagSet;

int32 ArrayIterations = 0;
float32 SumMs = 0.0f;
for (float32 Sample : EmptyFrameTimes)
{
	SumMs += Sample;
	ArrayIterations += 1;
}

int32 MapIterations = 0;
int32 MapTotal = 0;
for (auto Key, auto Value : EmptyCategoryCounts)
{
	MapTotal += Value;
	MapIterations += 1;
}

int32 SetIterations = 0;
for (FName Tag : EmptyTagSet)
{
	SetIterations += 1;
}

float32 SafeAverageMs = EmptyFrameTimes.Num() > 0 ? (SumMs / float32(EmptyFrameTimes.Num())) : 0.0f;
bool bContainsMissingKey = EmptyCategoryCounts.Contains(n"MissingCategory");
bool bContainsMissingTag = EmptyTagSet.Contains(n"MissingTag");

FJsonObject Report;
Report.SetNumberField("arrayNum", EmptyFrameTimes.Num());
Report.SetNumberField("mapNum", EmptyCategoryCounts.Num());
Report.SetNumberField("setNum", EmptyTagSet.Num());
Report.SetNumberField("totalIterations", ArrayIterations + MapIterations + SetIterations);
Report.SetNumberField("safeAverageMs", SafeAverageMs);
Report.SetBoolField("containsMissingKey", bContainsMissingKey);
Report.SetBoolField("containsMissingTag", bContainsMissingTag);

Log(f"Empty container audit complete: iterations={ArrayIterations + MapIterations + SetIterations}, safeAvg={SafeAverageMs}");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
