#pragma once

#include "CoreMinimal.h"

struct FAngelscriptFMathBinds
{
	template<typename TValue, typename TAlpha>
	static TValue EaseIn(const TValue& A, const TValue& B, TAlpha Alpha, TAlpha Exp)
	{
		return FMath::InterpEaseIn<TValue>(A, B, Alpha, Exp);
	}

	template<typename TValue, typename TAlpha>
	static TValue EaseOut(const TValue& A, const TValue& B, TAlpha Alpha, TAlpha Exp)
	{
		return FMath::InterpEaseOut<TValue>(A, B, Alpha, Exp);
	}

	template<typename TValue, typename TAlpha>
	static TValue EaseInOut(const TValue& A, const TValue& B, TAlpha Alpha, TAlpha Exp)
	{
		return FMath::InterpEaseInOut<TValue>(A, B, Alpha, Exp);
	}

	template<typename TValue, typename TAlpha>
	static TValue SinusoidalIn(const TValue& A, const TValue& B, TAlpha Alpha)
	{
		return FMath::InterpSinIn<TValue>(A, B, Alpha);
	}

	template<typename TValue, typename TAlpha>
	static TValue SinusoidalOut(const TValue& A, const TValue& B, TAlpha Alpha)
	{
		return FMath::InterpSinOut<TValue>(A, B, Alpha);
	}

	template<typename TValue, typename TAlpha>
	static TValue SinusoidalInOut(const TValue& A, const TValue& B, TAlpha Alpha)
	{
		return FMath::InterpSinInOut<TValue>(A, B, Alpha);
	}

	template<typename TValue, typename TAlpha>
	static TValue ExpoIn(const TValue& A, const TValue& B, TAlpha Alpha)
	{
		return FMath::InterpExpoIn<TValue>(A, B, Alpha);
	}

	template<typename TValue, typename TAlpha>
	static TValue ExpoOut(const TValue& A, const TValue& B, TAlpha Alpha)
	{
		return FMath::InterpExpoOut<TValue>(A, B, Alpha);
	}

	template<typename TValue, typename TAlpha>
	static TValue ExpoInOut(const TValue& A, const TValue& B, TAlpha Alpha)
	{
		return FMath::InterpExpoInOut<TValue>(A, B, Alpha);
	}

	template<typename TValue, typename TAlpha>
	static TValue CircularIn(const TValue& A, const TValue& B, TAlpha Alpha)
	{
		return FMath::InterpCircularIn<TValue>(A, B, Alpha);
	}

	template<typename TValue, typename TAlpha>
	static TValue CircularOut(const TValue& A, const TValue& B, TAlpha Alpha)
	{
		return FMath::InterpCircularOut<TValue>(A, B, Alpha);
	}

	template<typename TValue, typename TAlpha>
	static TValue CircularInOut(const TValue& A, const TValue& B, TAlpha Alpha)
	{
		return FMath::InterpCircularInOut<TValue>(A, B, Alpha);
	}

	static int32 IntegerDivisionTruncInt32(int32 Value, int32 DivideBy);
	static int64 IntegerDivisionTruncInt64(int64 Value, int64 DivideBy);
	static uint32 IntegerDivisionTruncUInt32(uint32 Value, uint32 DivideBy);
	static uint64 IntegerDivisionTruncUInt64(uint64 Value, uint64 DivideBy);

	static void SinCosFloat(float& ScalarSin, float& ScalarCos, float Value);
	static void SinCosDouble(double& ScalarSin, double& ScalarCos, double Value);
	static float ModfFloat(float InValue, float& OutIntPart);
	static double ModfDouble(double InValue, double& OutIntPart);
	static double WrapDouble(double X, double Min, double Max);
	static float WrapFloat(float X, float Min, float Max);
	static int32 WrapInt(int32 X, int32 Min, int32 Max);
	static uint32 WrapIndexUInt(uint32 Value, uint32 Min, uint32 Max);
};
