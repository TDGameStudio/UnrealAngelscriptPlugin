#include "Bind_FMath.h"

#include "AngelscriptEngine.h"

int32 FAngelscriptFMathBinds::IntegerDivisionTruncInt32(int32 Value, int32 DivideBy)
{
	if (DivideBy == 0)
	{
		FAngelscriptEngine::Throw("Division by zero");
		return 0;
	}
	else if (Value == int32(0x80000000))
	{
		FAngelscriptEngine::Throw("Overflow in integer division");
		return 0;
	}

	return Value / DivideBy;
}

int64 FAngelscriptFMathBinds::IntegerDivisionTruncInt64(int64 Value, int64 DivideBy)
{
	if (DivideBy == 0)
	{
		FAngelscriptEngine::Throw("Division by zero");
		return 0;
	}
	else if (Value == (int64(1) << 63))
	{
		FAngelscriptEngine::Throw("Overflow in integer division");
		return 0;
	}

	return Value / DivideBy;
}

uint32 FAngelscriptFMathBinds::IntegerDivisionTruncUInt32(uint32 Value, uint32 DivideBy)
{
	if (DivideBy == 0)
	{
		FAngelscriptEngine::Throw("Division by zero");
		return 0;
	}

	return Value / DivideBy;
}

uint64 FAngelscriptFMathBinds::IntegerDivisionTruncUInt64(uint64 Value, uint64 DivideBy)
{
	if (DivideBy == 0)
	{
		FAngelscriptEngine::Throw("Division by zero");
		return 0;
	}

	return Value / DivideBy;
}

void FAngelscriptFMathBinds::SinCosFloat(float& ScalarSin, float& ScalarCos, float Value)
{
	FMath::SinCos(&ScalarSin, &ScalarCos, Value);
}

void FAngelscriptFMathBinds::SinCosDouble(double& ScalarSin, double& ScalarCos, double Value)
{
	FMath::SinCos(&ScalarSin, &ScalarCos, Value);
}

float FAngelscriptFMathBinds::ModfFloat(float InValue, float& OutIntPart)
{
	return FMath::Modf(InValue, &OutIntPart);
}

double FAngelscriptFMathBinds::ModfDouble(double InValue, double& OutIntPart)
{
	return FMath::Modf(InValue, &OutIntPart);
}

double FAngelscriptFMathBinds::WrapDouble(double X, double Min, double Max)
{
	// Avoid FMath::Wrap while-loops which can be slow on large values.
	const double Range = FMath::Abs(Max - Min);
	if (X < Min)
	{
		if (Range < UE_DOUBLE_SMALL_NUMBER)
		{
			return Min;
		}

		const double Remainder = FMath::Fmod(Min - X, Range);
		return Remainder == 0.0 ? Min : Max - Remainder;
	}
	else if (X > Max)
	{
		if (Range < UE_DOUBLE_SMALL_NUMBER)
		{
			return Max;
		}

		const double Remainder = FMath::Fmod(X - Max, Range);
		return Remainder == 0.0 ? Max : Min + Remainder;
	}
	else
	{
		return X;
	}
}

float FAngelscriptFMathBinds::WrapFloat(float X, float Min, float Max)
{
	// Avoid FMath::Wrap while-loops which can be slow on large values.
	const float Range = FMath::Abs(Max - Min);
	if (X < Min)
	{
		if (Range < UE_DOUBLE_SMALL_NUMBER)
		{
			return Min;
		}

		const float Remainder = FMath::Fmod(Min - X, Range);
		return Remainder == 0.f ? Min : Max - Remainder;
	}
	else if (X > Max)
	{
		if (Range < UE_DOUBLE_SMALL_NUMBER)
		{
			return Max;
		}

		const float Remainder = FMath::Fmod(X - Max, Range);
		return Remainder == 0.f ? Max : Min + Remainder;
	}
	else
	{
		return X;
	}
}

int32 FAngelscriptFMathBinds::WrapInt(int32 X, int32 Min, int32 Max)
{
	// Avoid FMath::Wrap while-loops which can be slow on large values.
	const int32 Range = FMath::Abs(Max - Min);
	if (X < Min)
	{
		if (Range == 0)
		{
			return Min;
		}

		const int32 Remainder = (Min - X) % Range;
		return Remainder == 0 ? Min : Max - Remainder;
	}
	else if (X > Max)
	{
		if (Range == 0)
		{
			return Max;
		}

		const int32 Remainder = (X - Max) % Range;
		return Remainder == 0 ? Max : Min + Remainder;
	}
	else
	{
		return X;
	}
}

uint32 FAngelscriptFMathBinds::WrapIndexUInt(uint32 Value, uint32 Min, uint32 Max)
{
	if (Min == Max)
	{
		return Min;
	}
	else if (Min > Max)
	{
		Swap(Min, Max);
	}

	const int64 WideMin = static_cast<int64>(Min);
	const int64 Range = static_cast<int64>(Max) - WideMin;
	int64 ModValue = (static_cast<int64>(Value) - WideMin) % Range;
	if (ModValue < 0)
	{
		ModValue += Range;
	}
	return static_cast<uint32>(WideMin + ModValue);
}
