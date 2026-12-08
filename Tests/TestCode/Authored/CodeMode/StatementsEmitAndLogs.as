/**
 * @version v1
 * @summary Statements-mode evaluation with structured emit, JSON payload, log/warning separation, math clamping, vectors, arrays, and maps.
 * @topic CodeMode
 * @topic CodeModeBind
 *
 * emit-structured-and-logs
 * set-result-json-with-containers
 * math-vector-and-map-summary
 */
/**
 * @begin emit-structured-and-logs
 * @summary Statements snippet emitting structured text via CodeMode::Emit while keeping Log and Warning output separate.
 * @topic CodeMode
 */
UE_LOGFMT(LogAngelscript, Log, "Starting telemetry normalization pass.");
UE_LOGFMT(LogAngelscript, Warning, "Clamp boundary triggered on raw sensor sample.");

float64 RawTemp = 128.5;
float64 ClampedTemp = FMath::Clamp(RawTemp, -40.0, 85.0);
FVector Offset(12.0, -4.5, 3.25);
float64 Distance = Offset.Size();

CodeMode::Emit(FString::Format("clamped={};distance={}", ClampedTemp, Distance));
UE_LOGFMT(LogAngelscript, Log, "Finished telemetry normalization pass.");
/** @end */
/**
 * @begin set-result-json-with-containers
 * @summary Statements snippet aggregating TArray<int32> metrics and serializing a structured JSON payload via CodeMode::SetResultJson.
 * @topic CodeMode
 */
TArray<int32> FrameBudgets;
FrameBudgets.Add(14);
FrameBudgets.Add(16);
FrameBudgets.Add(22);
FrameBudgets.Add(15);

int32 TotalMs = 0;
int32 OverBudgetCount = 0;
for (int32 Index = 0; Index < FrameBudgets.Num(); ++Index)
{
	int32 Sample = FMath::Clamp(FrameBudgets[Index], 0, 100);
	TotalMs += Sample;
	if (Sample > 16)
	{
		OverBudgetCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Frame sample exceeded 16ms budget: {}ms.", Sample);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Processed {} frame budget samples.", FrameBudgets.Num());
CodeMode::SetResultJson("{" + FString::Format("\"sampleCount\":{},\"totalMs\":{},\"overBudgetCount\":{}", FrameBudgets.Num(), TotalMs, OverBudgetCount) + "}");
/** @end */
/**
 * @begin math-vector-and-map-summary
 * @summary Statements snippet computing vector bounds and TMap<FName, int32> category totals before emitting JSON.
 * @topic CodeMode
 */
TMap<FName, int32> CategoryCounts;
CategoryCounts.Add(FName("StaticMesh"), 12);
CategoryCounts.Add(FName("Light"), 4);
CategoryCounts.Add(FName("Trigger"), 3);

FVector MinBound(-100.0, -50.0, 0.0);
FVector MaxBound(250.0, 150.0, 400.0);
FVector Extent = MaxBound - MinBound;

int32 MeshCount = 0;
CategoryCounts.Find(FName("StaticMesh"), MeshCount);
int32 LightCount = 0;
CategoryCounts.Find(FName("Light"), LightCount);

UE_LOGFMT(LogAngelscript, Log, "Computed category counts and world bounds.");
CodeMode::SetResultJson("{" + FString::Format("\"staticMeshCount\":{},\"lightCount\":{},\"extentX\":{},\"extentY\":{},\"extentZ\":{}", MeshCount, LightCount, Extent.X, Extent.Y, Extent.Z) + "}");
/** @end */
