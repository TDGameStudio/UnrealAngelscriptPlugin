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
Log("Starting telemetry normalization pass.");
Warning("Clamp boundary triggered on raw sensor sample.");

float64 RawTemp = 128.5;
float64 ClampedTemp = FMath::Clamp(RawTemp, -40.0, 85.0);
FVector Offset(12.0, -4.5, 3.25);
float64 Distance = Offset.Size();

CodeMode::Emit(f"clamped={ClampedTemp};distance={Distance}");
Log("Finished telemetry normalization pass.");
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
		Warning(f"Frame sample exceeded 16ms budget: {Sample}ms.");
	}
}

Log(f"Processed {FrameBudgets.Num()} frame budget samples.");
CodeMode::SetResultJson("{" + f"\"sampleCount\":{FrameBudgets.Num()},\"totalMs\":{TotalMs},\"overBudgetCount\":{OverBudgetCount}" + "}");
/** @end */
/**
 * @begin math-vector-and-map-summary
 * @summary Statements snippet computing vector bounds and TMap<FName, int32> category totals before emitting JSON.
 * @topic CodeMode
 */
TMap<FName, int32> CategoryCounts;
CategoryCounts.Add(n"StaticMesh", 12);
CategoryCounts.Add(n"Light", 4);
CategoryCounts.Add(n"Trigger", 3);

FVector MinBound(-100.0, -50.0, 0.0);
FVector MaxBound(250.0, 150.0, 400.0);
FVector Extent = MaxBound - MinBound;

int32 MeshCount = 0;
CategoryCounts.Find(n"StaticMesh", MeshCount);
int32 LightCount = 0;
CategoryCounts.Find(n"Light", LightCount);

Log("Computed category counts and world bounds.");
CodeMode::SetResultJson("{" + f"\"staticMeshCount\":{MeshCount},\"lightCount\":{LightCount},\"extentX\":{Extent.X},\"extentY\":{Extent.Y},\"extentZ\":{Extent.Z}" + "}");
/** @end */
