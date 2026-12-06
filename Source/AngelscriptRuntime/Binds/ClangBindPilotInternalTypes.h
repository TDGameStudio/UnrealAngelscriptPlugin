#pragma once

/**
 * Internal non-USTRUCT, non-*_API value struct exposed to AngelScript purely via
 * AngelscriptClangBindTool (Clang LibTooling AST -> InModuleShard).
 */
struct FClangPilotInternalMetrics
{
	/** Number of accumulated samples. */
	int Count = 0;

	/** Multiplicative weight applied to the accumulated score. */
	double Scale = 1.0;

	/** Whether this metrics record is currently active. */
	bool bActive = true;

	/** Computes the weighted score plus an optional bias. */
	[[nodiscard]] double ComputeWeighted(double Bias) const
	{
		return bActive ? (static_cast<double>(Count) * Scale + Bias) : Bias;
	}

	/** Adds a delta sample count in place. */
	void AddSample(int Delta)
	{
		Count += Delta;
	}

	/** Resets metrics back to neutral defaults. */
	void Reset()
	{
		Count = 0;
		Scale = 1.0;
		bActive = true;
	}
};

/**
 * Internal non-UCLASS, non-*_API C++ utility class whose static methods are
 * exposed to AngelScript without any UFUNCTION() or DLL export macro.
 */
class FClangPilotInternalService
{
public:
	/** Deterministic integer checksum helper. */
	[[nodiscard]] static int ComputeChecksum(int A, int B)
	{
		return (A * 31) ^ (B + 17);
	}

	/** Clamps Value into [MinVal, MaxVal]. */
	[[nodiscard]] static double ClampRange(double Value, double MinVal, double MaxVal)
	{
		if (Value < MinVal)
		{
			return MinVal;
		}
		if (Value > MaxVal)
		{
			return MaxVal;
		}
		return Value;
	}

	/** Constructs an initialized FClangPilotInternalMetrics record. */
	[[nodiscard]] static FClangPilotInternalMetrics MakeMetrics(int InitialCount, double InitialScale)
	{
		FClangPilotInternalMetrics Out;
		Out.Count = InitialCount;
		Out.Scale = InitialScale;
		Out.bActive = true;
		return Out;
	}
};
