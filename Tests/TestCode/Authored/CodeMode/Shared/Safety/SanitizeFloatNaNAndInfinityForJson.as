/**
 * @version v1
 * @summary Sanitizes floating-point NaN and positive or negative infinity values into RFC-8259 safe JSON fields before emit.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:NumericSanitization
 *
 * sanitize-float-na-n-and-infinity-for-json
 */
/**
 * @begin sanitize-float-na-n-and-infinity-for-json
 * @summary Generates NaN, +Inf, -Inf, and finite samples, detects non-finite floats, and serializes clean fallback tags into FJsonObject.
 * @topic CodeMode
 */
float64 PosInf = FMath::Exp(1000.0);
float64 NegInf = -FMath::Exp(1000.0);
float64 QuietNaN = FMath::Sqrt(-1.0);

TArray<FString> Labels;
Labels.Add("finiteNormal");
Labels.Add("positiveInfinity");
Labels.Add("negativeInfinity");
Labels.Add("quietNaN");

TArray<float64> Samples;
Samples.Add(42.125);
Samples.Add(PosInf);
Samples.Add(NegInf);
Samples.Add(QuietNaN);

int32 NaNCount = 0;
int32 InfCount = 0;
int32 FiniteCount = 0;
FJsonArray SanitizedEntries;

for (int32 Index = 0; Index < Samples.Num(); ++Index)
{
	float64 Value = Samples[Index];
	FJsonObject Entry;
	Entry.SetStringField("name", Labels[Index]);

	if (FMath::IsNaN(Value))
	{
		NaNCount += 1;
		Entry.SetBoolField("isFinite", false);
		Entry.SetStringField("sanitizedState", "NaN");
		Entry.SetNumberField("safeNumericValue", 0.0);
	}
	else if (!FMath::IsFinite(Value))
	{
		InfCount += 1;
		Entry.SetBoolField("isFinite", false);
		Entry.SetStringField("sanitizedState", Value > 0.0 ? "+Infinity" : "-Infinity");
		Entry.SetNumberField("safeNumericValue", 0.0);
	}
	else
	{
		FiniteCount += 1;
		Entry.SetBoolField("isFinite", true);
		Entry.SetStringField("sanitizedState", "Finite");
		Entry.SetNumberField("safeNumericValue", Value);
	}
	SanitizedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("finiteCount", FiniteCount);
Report.SetNumberField("nanCount", NaNCount);
Report.SetNumberField("infCount", InfCount);
Report.SetArrayField("entries", SanitizedEntries);

UE_LOGFMT(LogAngelscript, Log, "Sanitized floats: finite={}, nan={}, inf={}", FiniteCount, NaNCount, InfCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
