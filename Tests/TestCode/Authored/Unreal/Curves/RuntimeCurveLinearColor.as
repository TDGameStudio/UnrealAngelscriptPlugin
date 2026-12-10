/**
 * @summary RuntimeCurveLinearColor mixin key insertion and UCurveFloat, UCurveVector, and UCurveLinearColor evaluation and range queries.
 * @topic Unreal, Curves, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin runtime-curve-linear-color-add-default-key
 * @summary Adding default RGBA keys to a runtime linear color curve succeeds across multiple time stamps.
 */
int VerifyGroup()
{
	FRuntimeCurveLinearColor ColorCurve;
	ColorCurve.AddDefaultKey(0.0f, FLinearColor(0.0f, 0.25f, 0.5f, 1.0f));
	ColorCurve.AddDefaultKey(1.0f, FLinearColor(1.0f, 0.75f, 0.25f, 0.5f));
	ColorCurve.AddDefaultKey(2.0f, FLinearColor(0.5f, 0.5f, 1.0f, 1.0f));

	FRuntimeCurveLinearColor CopiedCurve = ColorCurve;
	CopiedCurve.AddDefaultKey(3.0f, FLinearColor(0.25f, 0.5f, 0.75f, 1.0f));

	return 0;
}
/** @end */

/**
 * @begin curve-float-asset-evaluation-and-ranges
 * @summary Evaluating a populated transient UCurveFloat returns expected values and accurate time and value ranges.
 */
int VerifyGroup()
{
	UCurveFloat FloatCurve = Cast<UCurveFloat>(NewObject(GetTransientPackage(), UCurveFloat::StaticClass()));
	if (FloatCurve == nullptr)
	{
		return 1;
	}

	FloatCurve.AddLinearCurveKey(1.0f, 10.0f);
	FloatCurve.AddLinearCurveKey(5.0f, 50.0f);

	float32 MidSample = FloatCurve.GetFloatValue(3.0f);
	if (FMath::Abs(MidSample - 30.0f) > 0.01f)
	{
		return 2;
	}

	float32 MinTime = 0.0f;
	float32 MaxTime = 0.0f;
	FloatCurve.GetTimeRange(MinTime, MaxTime);
	if (FMath::Abs(MinTime - 1.0f) > 0.001f || FMath::Abs(MaxTime - 5.0f) > 0.001f)
	{
		return 3;
	}

	float32 MinVal = 0.0f;
	float32 MaxVal = 0.0f;
	FloatCurve.GetValueRange(MinVal, MaxVal);
	if (FMath::Abs(MinVal - 10.0f) > 0.001f || FMath::Abs(MaxVal - 50.0f) > 0.001f)
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin curve-vector-and-linear-color-assets
 * @summary Querying evaluation and range methods on transient UCurveVector and UCurveLinearColor assets returns safe default values.
 */
int VerifyGroup()
{
	UCurveVector VecCurve = Cast<UCurveVector>(NewObject(GetTransientPackage(), UCurveVector::StaticClass()));
	UCurveLinearColor ColorAsset = Cast<UCurveLinearColor>(NewObject(GetTransientPackage(), UCurveLinearColor::StaticClass()));
	if (VecCurve == nullptr || ColorAsset == nullptr)
	{
		return 1;
	}

	FVector SampleVec = VecCurve.GetVectorValue(0.5f);
	if (FMath::Abs(SampleVec.X) > 0.001 || FMath::Abs(SampleVec.Y) > 0.001 || FMath::Abs(SampleVec.Z) > 0.001)
	{
		return 2;
	}

	float32 VecMinTime = 1.0f;
	float32 VecMaxTime = 1.0f;
	VecCurve.GetTimeRange(VecMinTime, VecMaxTime);
	if (FMath::Abs(VecMinTime) > 0.001f || FMath::Abs(VecMaxTime) > 0.001f)
	{
		return 3;
	}

	float32 VecMinVal = 1.0f;
	float32 VecMaxVal = 1.0f;
	VecCurve.GetValueRange(VecMinVal, VecMaxVal);
	if (FMath::Abs(VecMinVal) > 0.001f || FMath::Abs(VecMaxVal) > 0.001f)
	{
		return 4;
	}

	FLinearColor SampleColor = ColorAsset.GetLinearColorValue(0.5f);
	if (FMath::Abs(SampleColor.R) > 0.001f ||
		FMath::Abs(SampleColor.G) > 0.001f ||
		FMath::Abs(SampleColor.B) > 0.001f ||
		FMath::Abs(SampleColor.A - 1.0f) > 0.001f)
	{
		return 5;
	}

	float32 ColorMinTime = 1.0f;
	float32 ColorMaxTime = 1.0f;
	ColorAsset.GetTimeRange(ColorMinTime, ColorMaxTime);
	if (FMath::Abs(ColorMinTime) > 0.001f || FMath::Abs(ColorMaxTime) > 0.001f)
	{
		return 6;
	}

	float32 ColorMinVal = 1.0f;
	float32 ColorMaxVal = 1.0f;
	ColorAsset.GetValueRange(ColorMinVal, ColorMaxVal);
	if (FMath::Abs(ColorMinVal) > 0.001f || FMath::Abs(ColorMaxVal) > 0.001f)
	{
		return 7;
	}

	return 0;
}
/** @end */
