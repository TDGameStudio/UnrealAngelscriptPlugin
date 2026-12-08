/**
 * @version v1
 * @summary Aggregates a 4096-entry float TArray into deterministic histogram buckets and anomaly counts within step budgets.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ContainerBoundary
 *
 * histogram-large-array-within-step-budget
 */
/**
 * @begin histogram-large-array-within-step-budget
 * @summary Generates 4096 deterministic draw-cost samples, classifies them into four latency buckets, and emits summary JSON within step limits.
 * @topic CodeMode
 */
const int32 SampleCount = 4096;
TArray<float32> DrawCostsMs;
DrawCostsMs.Reserve(SampleCount);

for (int32 Index = 0; Index < SampleCount; ++Index)
{
	float32 CostMs = float32((Index * 37) % 100) * 0.25f;
	if ((Index % 257) == 0)
	{
		CostMs += 18.5f;
	}
	DrawCostsMs.Add(CostMs);
}

int32 BucketUnder4Ms = 0;
int32 Bucket4To8Ms = 0;
int32 Bucket8To16Ms = 0;
int32 BucketOver16Ms = 0;
float32 MaxCostMs = 0.0f;
float32 TotalCostMs = 0.0f;

for (int32 Index = 0; Index < DrawCostsMs.Num(); ++Index)
{
	float32 Value = DrawCostsMs[Index];
	TotalCostMs += Value;
	if (Value > MaxCostMs)
	{
		MaxCostMs = Value;
	}
	if (Value < 4.0f)
	{
		BucketUnder4Ms += 1;
	}
	else if (Value < 8.0f)
	{
		Bucket4To8Ms += 1;
	}
	else if (Value < 16.0f)
	{
		Bucket8To16Ms += 1;
	}
	else
	{
		BucketOver16Ms += 1;
	}
}

FJsonObject Buckets;
Buckets.SetNumberField("under4ms", BucketUnder4Ms);
Buckets.SetNumberField("ms4To8", Bucket4To8Ms);
Buckets.SetNumberField("ms8To16", Bucket8To16Ms);
Buckets.SetNumberField("over16ms", BucketOver16Ms);

FJsonObject Report;
Report.SetNumberField("sampleCount", DrawCostsMs.Num());
Report.SetNumberField("averageMs", TotalCostMs / float32(DrawCostsMs.Num()));
Report.SetNumberField("maxMs", MaxCostMs);
Report.SetObjectField("buckets", Buckets);

UE_LOGFMT(LogAngelscript, Log, "Histogrammed {} samples: spikesOver16ms={}, maxMs={}", DrawCostsMs.Num(), BucketOver16Ms, MaxCostMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
