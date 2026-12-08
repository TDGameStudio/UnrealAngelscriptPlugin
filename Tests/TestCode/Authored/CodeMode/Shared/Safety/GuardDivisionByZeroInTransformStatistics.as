/**
 * @version v1
 * @summary Guards transform scale inversion and bounding-box density calculations against zero-extent division by zero.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:NumericSanitization
 *
 * guard-division-by-zero-in-transform-statistics
 */
/**
 * @begin guard-division-by-zero-in-transform-statistics
 * @summary Evaluates degenerate zero-scale and zero-volume actor bounds safely and reports guarded fallback counts in JSON.
 * @topic CodeMode
 */
TArray<FVector> SampleExtents;
SampleExtents.Add(FVector(100.0, 200.0, 50.0));
SampleExtents.Add(FVector(0.0, 0.0, 0.0));
SampleExtents.Add(FVector(10.0, 0.0, 25.0));
SampleExtents.Add(FVector(-5.0, 12.0, 8.0));

const float64 Epsilon = 1.0e-4;
int32 DegenerateCount = 0;
int32 ValidVolumeCount = 0;
FJsonArray ExtentSummaries;

for (int32 Index = 0; Index < SampleExtents.Num(); ++Index)
{
	FVector Extent = SampleExtents[Index];
	float64 Volume = FMath::Abs(Extent.X * Extent.Y * Extent.Z);
	FJsonObject Entry;
	Entry.SetNumberField("index", Index);

	if (Volume < Epsilon)
	{
		DegenerateCount += 1;
		Entry.SetBoolField("degenerate", true);
		Entry.SetNumberField("densityRatio", 0.0);
	}
	else
	{
		ValidVolumeCount += 1;
		float64 SurfaceArea = 2.0 * (FMath::Abs(Extent.X * Extent.Y) + FMath::Abs(Extent.Y * Extent.Z) + FMath::Abs(Extent.Z * Extent.X));
		Entry.SetBoolField("degenerate", false);
		Entry.SetNumberField("densityRatio", SurfaceArea / Volume);
	}
	ExtentSummaries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalSamples", SampleExtents.Num());
Report.SetNumberField("validVolumeCount", ValidVolumeCount);
Report.SetNumberField("degenerateCount", DegenerateCount);
Report.SetArrayField("extents", ExtentSummaries);

UE_LOGFMT(LogAngelscript, Log, "Transform statistics guarded: valid={}, degenerate={}", ValidVolumeCount, DegenerateCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
