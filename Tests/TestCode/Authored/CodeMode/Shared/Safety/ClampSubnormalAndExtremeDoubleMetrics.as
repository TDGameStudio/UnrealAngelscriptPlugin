/**
 * @version v1
 * @summary Clamps subnormal floats, negative zero, and extreme finite double magnitudes into canonical JSON-safe bounds.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:NumericSanitization
 *
 * clamp-subnormal-and-extreme-double-metrics
 */
/**
 * @begin clamp-subnormal-and-extreme-double-metrics
 * @summary Normalizes denormal tiny magnitudes, signed negative zero, and huge finite doubles before emitting structured JSON metrics.
 * @topic CodeMode
 */
TArray<float64> RawValues;
RawValues.Add(-0.0);
RawValues.Add(1.0e-320);
RawValues.Add(-1.0e-315);
RawValues.Add(1.0e300);
RawValues.Add(-1.0e300);
RawValues.Add(3.14159265);

const float64 SubnormalFloor = 1.0e-12;
const float64 MaxSafeMagnitude = 1.0e12;

int32 FlushedToZeroCount = 0;
int32 ClampedMagnitudeCount = 0;
FJsonArray NormalizedList;

for (int32 Index = 0; Index < RawValues.Num(); ++Index)
{
	float64 Candidate = RawValues[Index];
	float64 Clean = Candidate;

	if (FMath::Abs(Clean) < SubnormalFloor)
	{
		Clean = 0.0;
		FlushedToZeroCount += 1;
	}
	else if (FMath::Abs(Clean) > MaxSafeMagnitude)
	{
		Clean = Clean > 0.0 ? MaxSafeMagnitude : -MaxSafeMagnitude;
		ClampedMagnitudeCount += 1;
	}

	FJsonObject Item;
	Item.SetNumberField("index", Index);
	Item.SetNumberField("normalizedValue", Clean);
	NormalizedList.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("inputCount", RawValues.Num());
Report.SetNumberField("flushedToZeroCount", FlushedToZeroCount);
Report.SetNumberField("clampedMagnitudeCount", ClampedMagnitudeCount);
Report.SetArrayField("normalized", NormalizedList);

UE_LOGFMT(LogAngelscript, Log, "Normalized {} extreme floats: zeroFlushed={}, clamped={}", RawValues.Num(), FlushedToZeroCount, ClampedMagnitudeCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
