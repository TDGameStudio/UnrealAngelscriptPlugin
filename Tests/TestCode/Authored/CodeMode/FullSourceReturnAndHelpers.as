/**
 * @version v1
 * @summary FullSource-mode evaluation with FString Main() structured returns, local pure helpers, FTransform/FRotator/FLinearColor, and void Main() with CodeMode::SetResultJson.
 * @topic CodeMode
 * @topic CodeModeBind
 *
 * fullsource-string-main-with-helpers
 * fullsource-transform-rotator-color
 * fullsource-void-main-result-json
 */
/**
 * @begin fullsource-string-main-with-helpers
 * @summary FullSource snippet defining local pure helper functions and returning a structured JSON string from FString Main().
 * @topic CodeMode
 */
float64 ComputeClampedRatio(float64 Numerator, float64 Denominator)
{
	if (Denominator <= 0.0)
	{
		return 0.0;
	}
	return FMath::Clamp(Numerator / Denominator, 0.0, 1.0);
}

FString ClassifyLoadTier(float64 Ratio)
{
	if (Ratio >= 0.85)
	{
		return "critical";
	}
	if (Ratio >= 0.5)
	{
		return "elevated";
	}
	return "nominal";
}

FString Main()
{
	float64 Ratio = ComputeClampedRatio(72.0, 100.0);
	FString Tier = ClassifyLoadTier(Ratio);

	UE_LOGFMT(LogAngelscript, Log, "Evaluated memory pressure ratio={} tier={}.", Ratio, Tier);

	return "{" + FString::Format("\"ratio\":{},\"tier\":\"{}\"", Ratio, Tier) + "}";
}
/** @end */
/**
 * @begin fullsource-transform-rotator-color
 * @summary FullSource snippet exercising FTransform, FRotator, and FLinearColor math helpers before returning structured JSON.
 * @topic CodeMode
 */
FTransform BuildPlacementTransform(const FVector& BaseLocation, float64 YawDegrees, float64 UniformScale)
{
	FRotator Rotation(0.0, YawDegrees, 0.0);
	FVector Scale(UniformScale, UniformScale, UniformScale);
	return FTransform(Rotation, BaseLocation, Scale);
}

FLinearColor BlendAccentColor(const FLinearColor& Primary, const FLinearColor& Secondary, float32 Alpha)
{
	float32 ClampedAlpha = FMath::Clamp(Alpha, float32(0.0), float32(1.0));
	float32 InvAlpha = float32(1.0) - ClampedAlpha;
	return FLinearColor(
		Primary.R * InvAlpha + Secondary.R * ClampedAlpha,
		Primary.G * InvAlpha + Secondary.G * ClampedAlpha,
		Primary.B * InvAlpha + Secondary.B * ClampedAlpha,
		float32(1.0));
}

FString Main()
{
	FTransform Placement = BuildPlacementTransform(FVector(120.0, 45.0, 10.0), 90.0, 1.5);
	FVector Location = Placement.GetLocation();
	FLinearColor Accent = BlendAccentColor(FLinearColor(1.0f, 0.2f, 0.1f, 1.0f), FLinearColor(0.1f, 0.6f, 1.0f, 1.0f), 0.5f);

	return "{" + FString::Format("\"locX\":{},\"locY\":{},\"locZ\":{},\"colorR\":{},\"colorG\":{},\"colorB\":{}", Location.X, Location.Y, Location.Z, Accent.R, Accent.G, Accent.B) + "}";
}
/** @end */
/**
 * @begin fullsource-void-main-result-json
 * @summary FullSource snippet using void Main() with local helper formatting and explicit CodeMode::SetResultJson output.
 * @topic CodeMode
 */
int32 SumPositiveValues(const TArray<int32>& Values)
{
	int32 Accumulator = 0;
	for (int32 Index = 0; Index < Values.Num(); ++Index)
	{
		if (Values[Index] > 0)
		{
			Accumulator += Values[Index];
		}
	}
	return Accumulator;
}

void Main()
{
	TArray<int32> Deltas;
	Deltas.Add(8);
	Deltas.Add(-3);
	Deltas.Add(12);
	Deltas.Add(5);

	int32 PositiveTotal = SumPositiveValues(Deltas);
	UE_LOGFMT(LogAngelscript, Log, "Positive delta sum: {}", PositiveTotal);

	CodeMode::SetResultJson("{" + FString::Format("\"positiveTotal\":{},\"inputCount\":{}", PositiveTotal, Deltas.Num()) + "}");
}
/** @end */
