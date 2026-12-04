/**
 * @version v1
 * @summary FMath fixture suite part 2 split from FMath.as.
 * @topic Unreal
 * @topic FMath
 */
/**
 * @begin trunc-to-int
 * @summary expected to be normalized.
 * @topic Unreal
 */
/**
 * @function ObserveTruncToIntNominal
 * @summary expected to be normalized.
 * @covers FMath.trunc-to-int
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveTruncToIntNominal()
{
	int32 Pos64 = Math::TruncToInt(1.9);
	int32 Neg64 = Math::TruncToInt(-1.9);
	float32 Pos32 = 1.9;
	float32 Neg32 = -1.9;
	int32 PosI32 = Math::TruncToInt(Pos32);
	int32 NegI32 = Math::TruncToInt(Neg32);
	return Pos64 == 1 && Neg64 == -1 && PosI32 == 1 && NegI32 == -1;
}
/** @end */
/**
 * @begin trunc-to-float
 * @summary Verify FMath trunc to float behavior.
 * @topic Unreal
 */
/**
 * @function ObserveTruncToFloatNominal
 * @summary is 2.
 * @covers FMath.trunc-to-float
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// is 2. FloorToInt(1.9) is 1
// and FloorToInt(-1.1) is -2. Zero stays 0.
// Boundary/ownership: Trunc preserves sign and drops the fraction. Floor
// rounds down. Call Math::. DefaultSafe; no fixture.
bool ObserveTruncToFloatNominal()
{
	float64 Pos64 = Math::TruncToFloat(1.9);
	float64 Neg64 = Math::TruncToFloat(-1.9);
	float64 Zero64 = Math::TruncToFloat(0.0);
	float32 Pos32In = 1.9;
	float32 Neg32In = -1.9;
	float32 Zero32In = 0.0;
	float32 Pos32 = Math::TruncToFloat(Pos32In);
	float32 Neg32 = Math::TruncToFloat(Neg32In);
	float32 Zero32 = Math::TruncToFloat(Zero32In);
	return Pos64 == 1.0 && Neg64 == -1.0 && Zero64 == 0.0 && Pos32 == 1.0 && Neg32 == -1.0 && Zero32 == 0.0;
}
/** @end */
/**
 * @begin trunc-to-double
 * @summary rounds down.
 * @topic Unreal
 */
/**
 * @function ObserveTruncToDoubleNominal
 * @summary rounds down.
 * @covers FMath.trunc-to-double
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// is 2. FloorToInt(1.9) is 1

bool ObserveTruncToDoubleNominal()
{
	float64 Pos = Math::TruncToDouble(1.9);
	float64 Neg = Math::TruncToDouble(-1.9);
	float64 Zero = Math::TruncToDouble(0.0);
	return Pos == 1.0 && Neg == -1.0 && Zero == 0.0;
}
/** @end */
/**
 * @begin round-to-int
 * @summary rounds down.
 * @topic Unreal
 */
/**
 * @function ObserveRoundToIntNominal
 * @summary rounds down.
 * @covers FMath.round-to-int
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// is 2. FloorToInt(1.9) is 1

bool ObserveRoundToIntNominal()
{
	int32 Pos64 = Math::RoundToInt(1.5);
	int32 Neg64 = Math::RoundToInt(-1.1);
	int32 Zero64 = Math::RoundToInt(0.0);
	float32 Pos32 = 1.5;
	float32 Neg32 = -1.1;
	int32 PosI32 = Math::RoundToInt(Pos32);
	int32 NegI32 = Math::RoundToInt(Neg32);
	return Pos64 == 2 && Neg64 == -1 && Zero64 == 0 && PosI32 == 2 && NegI32 == -1;
}
/** @end */
/**
 * @begin round-to-float
 * @summary rounds down.
 * @topic Unreal
 */
/**
 * @function ObserveRoundToFloatNominal
 * @summary rounds down.
 * @covers FMath.round-to-float
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// is 2. FloorToInt(1.9) is 1

bool ObserveRoundToFloatNominal()
{
	float64 Pos64 = Math::RoundToFloat(1.5);
	float64 Neg64 = Math::RoundToFloat(-1.1);
	float32 Pos32In = 1.5;
	float32 Neg32In = -1.1;
	float32 Pos32 = Math::RoundToFloat(Pos32In);
	float32 Neg32 = Math::RoundToFloat(Neg32In);
	return Pos64 == 2.0 && Neg64 == -1.0 && Pos32 == 2.0 && Neg32 == -1.0;
}
/** @end */
/**
 * @begin round-to-double
 * @summary rounds down.
 * @topic Unreal
 */
/**
 * @function ObserveRoundToDoubleNominal
 * @summary rounds down.
 * @covers FMath.round-to-double
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// is 2. FloorToInt(1.9) is 1

bool ObserveRoundToDoubleNominal()
{
	float64 Pos = Math::RoundToDouble(1.5);
	float64 Neg = Math::RoundToDouble(-1.1);
	float64 Zero = Math::RoundToDouble(0.0);
	return Pos == 2.0 && Neg == -1.0 && Zero == 0.0;
}
/** @end */
/**
 * @begin floor-to-int
 * @summary rounds down.
 * @topic Unreal
 */
/**
 * @function ObserveFloorToIntNominal
 * @summary rounds down.
 * @covers FMath.floor-to-int
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// is 2. FloorToInt(1.9) is 1

bool ObserveFloorToIntNominal()
{
	int32 Pos64 = Math::FloorToInt(1.9);
	int32 Neg64 = Math::FloorToInt(-1.1);
	int32 Zero64 = Math::FloorToInt(0.0);
	float32 Pos32 = 1.9;
	float32 Neg32 = -1.1;
	int32 PosI32 = Math::FloorToInt(Pos32);
	int32 NegI32 = Math::FloorToInt(Neg32);
	return Pos64 == 1 && Neg64 == -2 && Zero64 == 0 && PosI32 == 1 && NegI32 == -2;
}
/** @end */
/**
 * @begin floor-to-float
 * @summary Observe FMath floor to float behavior.
 * @topic Unreal
 */
/**
 * @function ObserveFloorToFloatNominal
 * @summary Observe FMath floor to float behavior.
 * @covers FMath.floor-to-float
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected
// observations: Floor(1.9) is 1 and Floor(-1.1) is -2. Ceil(1.1)
// is 2 and Ceil(-1.1) is -1. RoundFromZero(1.5) is 2 and RoundFromZero(-1.5)
// is -2.
// Boundary/ownership: Floor rounds down. Ceil rounds up. RoundFromZero
// pushes halfway cases away from zero. Call Math::.
bool ObserveFloorToFloatNominal()
{
	float64 Pos64 = Math::FloorToFloat(1.9);
	float64 Neg64 = Math::FloorToFloat(-1.1);
	float32 Pos32In = 1.9;
	float32 Neg32In = -1.1;
	float32 Pos32 = Math::FloorToFloat(Pos32In);
	float32 Neg32 = Math::FloorToFloat(Neg32In);
	return Pos64 == 1.0 && Neg64 == -2.0 && Pos32 == 1.0 && Neg32 == -2.0;
}
/** @end */
/**
 * @begin floor-to-double
 * @summary pushes halfway cases away from zero.
 * @topic Unreal
 */
/**
 * @function ObserveFloorToDoubleNominal
 * @summary pushes halfway cases away from zero.
 * @covers FMath.floor-to-double
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected

bool ObserveFloorToDoubleNominal()
{
	float64 Pos = Math::FloorToDouble(1.9);
	float64 Neg = Math::FloorToDouble(-1.1);
	float64 Zero = Math::FloorToDouble(0.0);
	return Pos == 1.0 && Neg == -2.0 && Zero == 0.0;
}
/** @end */
/**
 * @begin ceil-to-int
 * @summary pushes halfway cases away from zero.
 * @topic Unreal
 */
/**
 * @function ObserveCeilToIntNominal
 * @summary pushes halfway cases away from zero.
 * @covers FMath.ceil-to-int
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected

bool ObserveCeilToIntNominal()
{
	int32 Pos64 = Math::CeilToInt(1.1);
	int32 Neg64 = Math::CeilToInt(-1.1);
	int32 Zero64 = Math::CeilToInt(0.0);
	float32 Pos32 = 1.1;
	float32 Neg32 = -1.1;
	int32 PosI32 = Math::CeilToInt(Pos32);
	int32 NegI32 = Math::CeilToInt(Neg32);
	return Pos64 == 2 && Neg64 == -1 && Zero64 == 0 && PosI32 == 2 && NegI32 == -1;
}
/** @end */
/**
 * @begin ceil-to-float
 * @summary pushes halfway cases away from zero.
 * @topic Unreal
 */
/**
 * @function ObserveCeilToFloatNominal
 * @summary pushes halfway cases away from zero.
 * @covers FMath.ceil-to-float
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected

bool ObserveCeilToFloatNominal()
{
	float64 Pos64 = Math::CeilToFloat(1.1);
	float64 Neg64 = Math::CeilToFloat(-1.1);
	float32 Pos32In = 1.1;
	float32 Neg32In = -1.1;
	float32 Pos32 = Math::CeilToFloat(Pos32In);
	float32 Neg32 = Math::CeilToFloat(Neg32In);
	return Pos64 == 2.0 && Neg64 == -1.0 && Pos32 == 2.0 && Neg32 == -1.0;
}
/** @end */
/**
 * @begin ceil-to-double
 * @summary pushes halfway cases away from zero.
 * @topic Unreal
 */
/**
 * @function ObserveCeilToDoubleNominal
 * @summary pushes halfway cases away from zero.
 * @covers FMath.ceil-to-double
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected

bool ObserveCeilToDoubleNominal()
{
	float64 Pos = Math::CeilToDouble(1.1);
	float64 Neg = Math::CeilToDouble(-1.1);
	float64 Zero = Math::CeilToDouble(0.0);
	return Pos == 2.0 && Neg == -1.0 && Zero == 0.0;
}
/** @end */
/**
 * @begin round-from-zero
 * @summary pushes halfway cases away from zero.
 * @topic Unreal
 */
/**
 * @function ObserveRoundFromZeroNominal
 * @summary pushes halfway cases away from zero.
 * @covers FMath.round-from-zero
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected

bool ObserveRoundFromZeroNominal()
{
	float64 Pos64 = Math::RoundFromZero(1.5);
	float64 Neg64 = Math::RoundFromZero(-1.5);
	float64 Zero64 = Math::RoundFromZero(0.0);
	float32 Pos32In = 1.5;
	float32 Neg32In = -1.5;
	float32 Zero32In = 0.0;
	float32 Pos32 = Math::RoundFromZero(Pos32In);
	float32 Neg32 = Math::RoundFromZero(Neg32In);
	float32 Zero32 = Math::RoundFromZero(Zero32In);
	return Pos64 == 2.0 && Neg64 == -2.0 && Zero64 == 0.0 && Pos32 == 2.0 && Neg32 == -2.0 && Zero32 == 0.0;
}
/** @end */
/**
 * @begin inv-sqrt
 * @summary Observe FMath inv sqrt behavior.
 * @topic Unreal
 */
/**
 * @function ObserveInvSqrtNominal
 * @summary Observe FMath inv sqrt behavior.
 * @covers FMath.inv-sqrt
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected
// observations: InvSqrt(4) is 0.5. Fractional(1.25) is 0.25 and
// Fractional(-1.25) is -0.25. Frac(-1.25) is nonnegative. Exp(0) is 1.
// Exp2(3) is 8.
// Boundary/ownership: Fractional keeps the sign after truncating toward zero.
// Frac is the nonnegative remainder after flooring. Call Math::.
bool ObserveInvSqrtNominal()
{
	float64 Inv64 = Math::InvSqrt(4.0);
	float64 InvOne64 = Math::InvSqrt(1.0);
	float32 Four32 = 4.0;
	float32 One32 = 1.0;
	float32 Inv32 = Math::InvSqrt(Four32);
	float32 InvOne32 = Math::InvSqrt(One32);
	return Math::IsNearlyEqual(Inv64, 0.5) && Math::IsNearlyEqual(InvOne64, 1.0) && Math::IsNearlyEqual(Inv32, float32(0.5), float32(KINDA_SMALL_NUMBER)) && Math::IsNearlyEqual(InvOne32, float32(1.0), float32(KINDA_SMALL_NUMBER));
}
/** @end */
/**
 * @begin inv-sqrt-est
 * @summary Frac is the nonnegative remainder after flooring.
 * @topic Unreal
 */
/**
 * @function ObserveInvSqrtEstNominal
 * @summary Frac is the nonnegative remainder after flooring.
 * @covers FMath.inv-sqrt-est
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected

bool ObserveInvSqrtEstNominal()
{
	float64 Est64 = Math::InvSqrtEst(4.0);
	float64 EstOne64 = Math::InvSqrtEst(1.0);
	float32 Four32 = 4.0;
	float32 One32 = 1.0;
	float32 Est32 = Math::InvSqrtEst(Four32);
	float32 EstOne32 = Math::InvSqrtEst(One32);
	return Math::IsNearlyEqual(Est64, 0.5, 0.05) && Math::IsNearlyEqual(EstOne64, 1.0, 0.05) && Math::IsNearlyEqual(Est32, float32(0.5), float32(0.05)) && Math::IsNearlyEqual(EstOne32, float32(1.0), float32(0.05));
}
/** @end */
/**
 * @begin fractional
 * @summary Frac is the nonnegative remainder after flooring.
 * @topic Unreal
 */
/**
 * @function ObserveFractionalNominal
 * @summary Frac is the nonnegative remainder after flooring.
 * @covers FMath.fractional
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected

bool ObserveFractionalNominal()
{
	float64 Pos64 = Math::Fractional(1.25);
	float64 Neg64 = Math::Fractional(-1.25);
	float64 Whole64 = Math::Fractional(2.0);
	float32 Pos32In = 1.25;
	float32 Neg32In = -1.25;
	float32 Pos32 = Math::Fractional(Pos32In);
	float32 Neg32 = Math::Fractional(Neg32In);
	return Math::IsNearlyEqual(Pos64, 0.25) && Math::IsNearlyEqual(Neg64, -0.25) && Math::IsNearlyEqual(Whole64, 0.0) && Math::IsNearlyEqual(Pos32, float32(0.25)) && Math::IsNearlyEqual(Neg32, float32(-0.25));
}
/** @end */
/**
 * @begin frac
 * @summary Frac is the nonnegative remainder after flooring.
 * @topic Unreal
 */
/**
 * @function ObserveFracNominal
 * @summary Frac is the nonnegative remainder after flooring.
 * @covers FMath.frac
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected

bool ObserveFracNominal()
{
	float64 Pos64 = Math::Frac(1.25);
	float64 Neg64 = Math::Frac(-1.25);
	float64 Whole64 = Math::Frac(2.0);
	float32 Pos32In = 1.25;
	float32 Neg32In = -1.25;
	float32 Pos32 = Math::Frac(Pos32In);
	float32 Neg32 = Math::Frac(Neg32In);
	bool bFrac64 = Math::IsNearlyEqual(Pos64, 0.25) && Neg64 >= 0.0 && Neg64 < 1.0 && Math::IsNearlyEqual(Whole64, 0.0);
	bool bFrac32 = Math::IsNearlyEqual(Pos32, float32(0.25)) && Neg32 >= 0.0 && Neg32 < 1.0;
	return bFrac64 && bFrac32;
}
/** @end */
/**
 * @begin exp
 * @summary Frac is the nonnegative remainder after flooring.
 * @topic Unreal
 */
/**
 * @function ObserveExpNominal
 * @summary Frac is the nonnegative remainder after flooring.
 * @covers FMath.exp
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected

bool ObserveExpNominal()
{
	float64 ExpZero = Math::Exp(0.0);
	float64 ExpOne = Math::Exp(1.0);
	return Math::IsNearlyEqual(ExpZero, 1.0) && Math::IsNearlyEqual(ExpOne, EULERS_NUMBER, KINDA_SMALL_NUMBER);
}
/** @end */
/**
 * @begin exp-2
 * @summary Frac is the nonnegative remainder after flooring.
 * @topic Unreal
 */
/**
 * @function ObserveExp2Nominal
 * @summary Frac is the nonnegative remainder after flooring.
 * @covers FMath.exp-2
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected

bool ObserveExp2Nominal()
{
	float64 Exp2Zero = Math::Exp2(0.0);
	float64 Exp2Three = Math::Exp2(3.0);
	return Math::IsNearlyEqual(Exp2Zero, 1.0) && Math::IsNearlyEqual(Exp2Three, 8.0);
}
/** @end */
/**
 * @begin loge
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveLogeNominal
 * @summary Observe the container API.
 * @covers FMath.loge
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Loge(1) and Loge(EULERS_NUMBER); Log2(8); LogX(10, 100); Fmod(5,2)
// and Fmod(-5,2); Sin/Cos of 0 and HALF_PI; Acos(1) and Acos(0); Tan(0);
// Atan(0).
// Expected observations: Loge(1) is 0. Log2(8) is 3. LogX(10,100) is 2.
// Fmod(5,2) is 1. Sin(0) is 0 and Cos(0) is 1. Acos(1) is 0. Tan(0) and
// Atan(0) are 0.
// Boundary/ownership: Log Value is positive. Fmod Y is a nonzero divisor.
// Angles are radians. Call Math::.
bool ObserveLogeNominal()
{
	float64 LogOne = Math::Loge(1.0);
	float64 LogE = Math::Loge(EULERS_NUMBER);
	return Math::IsNearlyEqual(LogOne, 0.0) && Math::IsNearlyEqual(LogE, 1.0, KINDA_SMALL_NUMBER);
}
/** @end */
/**
 * @begin log-2
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveLog2Nominal
 * @summary Angles are radians.
 * @covers FMath.log-2
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveLog2Nominal()
{
	float64 LogTwo = Math::Log2(2.0);
	float64 LogEight = Math::Log2(8.0);
	return Math::IsNearlyEqual(LogTwo, 1.0) && Math::IsNearlyEqual(LogEight, 3.0);
}
/** @end */
/**
 * @begin log-x
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveLogXNominal
 * @summary Angles are radians.
 * @covers FMath.log-x
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveLogXNominal()
{
	float64 LogTenHundred = Math::LogX(10.0, 100.0);
	float64 LogTwoEight = Math::LogX(2.0, 8.0);
	return Math::IsNearlyEqual(LogTenHundred, 2.0) && Math::IsNearlyEqual(LogTwoEight, 3.0);
}
/** @end */
/**
 * @begin fmod
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveFmodNominal
 * @summary Angles are radians.
 * @covers FMath.fmod
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveFmodNominal()
{
	float64 Pos = Math::Fmod(5.0, 2.0);
	float64 Neg = Math::Fmod(-5.0, 2.0);
	float64 Whole = Math::Fmod(6.0, 2.0);
	return Math::IsNearlyEqual(Pos, 1.0) && Math::IsNearlyEqual(Neg, -1.0) && Math::IsNearlyEqual(Whole, 0.0);
}
/** @end */
/**
 * @begin sin
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveSinNominal
 * @summary Angles are radians.
 * @covers FMath.sin
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSinNominal()
{
	float64 SinZero = Math::Sin(0.0);
	float64 SinHalfPi = Math::Sin(HALF_PI);
	return Math::IsNearlyEqual(SinZero, 0.0) && Math::IsNearlyEqual(SinHalfPi, 1.0);
}
/** @end */
/**
 * @begin sinh
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveSinhNominal
 * @summary Angles are radians.
 * @covers FMath.sinh
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSinhNominal()
{
	float64 SinhZero = Math::Sinh(0.0);
	float64 SinhOne = Math::Sinh(1.0);
	return Math::IsNearlyEqual(SinhZero, 0.0) && SinhOne > 0.0;
}
/** @end */
/**
 * @begin cos
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveCosNominal
 * @summary Angles are radians.
 * @covers FMath.cos
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveCosNominal()
{
	float64 CosZero = Math::Cos(0.0);
	float64 CosPi = Math::Cos(PI);
	return Math::IsNearlyEqual(CosZero, 1.0) && Math::IsNearlyEqual(CosPi, -1.0);
}
/** @end */
/**
 * @begin acos
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveAcosNominal
 * @summary Angles are radians.
 * @covers FMath.acos
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveAcosNominal()
{
	float64 AcosOne = Math::Acos(1.0);
	float64 AcosZero = Math::Acos(0.0);
	return Math::IsNearlyEqual(AcosOne, 0.0) && Math::IsNearlyEqual(AcosZero, HALF_PI);
}
/** @end */
/**
 * @begin tan
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveTanNominal
 * @summary Angles are radians.
 * @covers FMath.tan
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveTanNominal()
{
	float64 TanZero = Math::Tan(0.0);
	float64 TanQuarter = Math::Tan(PI / 4.0);
	return Math::IsNearlyEqual(TanZero, 0.0) && Math::IsNearlyEqual(TanQuarter, 1.0, KINDA_SMALL_NUMBER);
}
/** @end */
/**
 * @begin atan
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveAtanNominal
 * @summary Angles are radians.
 * @covers FMath.atan
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveAtanNominal()
{
	float64 AtanZero = Math::Atan(0.0);
	float64 AtanOne = Math::Atan(1.0);
	return Math::IsNearlyEqual(AtanZero, 0.0) && Math::IsNearlyEqual(AtanOne, PI / 4.0);
}
/** @end */
/**
 * @begin atan-2
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveAtan2Nominal
 * @summary Observe the container API.
 * @covers FMath.atan-2
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Atan2(1,0) and Atan2(0,1); Sqrt(4); Pow(2,3); float32 Exp(0)/Exp2(3);
// Loge(1); Log2(8); LogX(10,100); Fmod(5,2); Sin(0) and Sin(HALF_PI).
// Expected observations: Atan2(1,0) is HALF_PI. Sqrt(4) is 2. Pow(2,3) is 8.
// Float32 Exp(0) is 1 and Exp2(3) is 8. Log and Fmod match the float64
// counterparts. Sin(HALF_PI) is 1.
// Boundary/ownership: Atan2 is quadrant-aware. Log Value is positive. Fmod Y
// is a nonzero divisor. Call Math::.
bool ObserveAtan2Nominal()
{
	float64 Atan2Y = Math::Atan2(1.0, 0.0);
	float64 Atan2X = Math::Atan2(0.0, 1.0);
	return Math::IsNearlyEqual(Atan2Y, HALF_PI) && Math::IsNearlyEqual(Atan2X, 0.0);
}
/** @end */
/**
 * @begin sqrt
 * @summary is a nonzero divisor.
 * @topic Unreal
 */
/**
 * @function ObserveSqrtNominal
 * @summary is a nonzero divisor.
 * @covers FMath.sqrt
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSqrtNominal()
{
	float64 SqrtFour = Math::Sqrt(4.0);
	float64 SqrtZero = Math::Sqrt(0.0);
	return Math::IsNearlyEqual(SqrtFour, 2.0) && Math::IsNearlyEqual(SqrtZero, 0.0);
}
/** @end */
/**
 * @begin pow
 * @summary is a nonzero divisor.
 * @topic Unreal
 */
/**
 * @function ObservePowNominal
 * @summary is a nonzero divisor.
 * @covers FMath.pow
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObservePowNominal()
{
	float64 Eight = Math::Pow(2.0, 3.0);
	float64 One = Math::Pow(5.0, 0.0);
	return Math::IsNearlyEqual(Eight, 8.0) && Math::IsNearlyEqual(One, 1.0);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_14-exp
 * @summary is a nonzero divisor.
 * @topic Unreal
 */
/**
 * @function ObserveExpNominal
 * @summary is a nonzero divisor.
 * @covers FMath.exp
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveExpNominal()
{
	float32 Zero32 = 0.0;
	float32 One32 = 1.0;
	float32 ExpZero = Math::Exp(Zero32);
	float32 ExpOne = Math::Exp(One32);
	return Math::IsNearlyEqual(ExpZero, float32(1.0)) && Math::IsNearlyEqual(ExpOne, float32(EULERS_NUMBER), float32(KINDA_SMALL_NUMBER));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_14-exp-2
 * @summary is a nonzero divisor.
 * @topic Unreal
 */
/**
 * @function ObserveExp2Nominal
 * @summary is a nonzero divisor.
 * @covers FMath.exp-2
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveExp2Nominal()
{
	float32 Zero32 = 0.0;
	float32 Three32 = 3.0;
	float32 Exp2Zero = Math::Exp2(Zero32);
	float32 Exp2Three = Math::Exp2(Three32);
	return Math::IsNearlyEqual(Exp2Zero, float32(1.0)) && Math::IsNearlyEqual(Exp2Three, float32(8.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_14-loge
 * @summary is a nonzero divisor.
 * @topic Unreal
 */
/**
 * @function ObserveLogeNominal
 * @summary is a nonzero divisor.
 * @covers FMath.loge
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveLogeNominal()
{
	float32 One32 = 1.0;
	float32 E32 = float32(EULERS_NUMBER);
	float32 LogOne = Math::Loge(One32);
	float32 LogE = Math::Loge(E32);
	return Math::IsNearlyEqual(LogOne, float32(0.0)) && Math::IsNearlyEqual(LogE, float32(1.0), float32(KINDA_SMALL_NUMBER));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_14-log-2
 * @summary is a nonzero divisor.
 * @topic Unreal
 */
/**
 * @function ObserveLog2Nominal
 * @summary is a nonzero divisor.
 * @covers FMath.log-2
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveLog2Nominal()
{
	float32 Two32 = 2.0;
	float32 Eight32 = 8.0;
	float32 LogTwo = Math::Log2(Two32);
	float32 LogEight = Math::Log2(Eight32);
	return Math::IsNearlyEqual(LogTwo, float32(1.0)) && Math::IsNearlyEqual(LogEight, float32(3.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_14-log-x
 * @summary is a nonzero divisor.
 * @topic Unreal
 */
/**
 * @function ObserveLogXNominal
 * @summary is a nonzero divisor.
 * @covers FMath.log-x
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveLogXNominal()
{
	float32 Ten32 = 10.0;
	float32 Hundred32 = 100.0;
	float32 Two32 = 2.0;
	float32 Eight32 = 8.0;
	float32 LogTenHundred = Math::LogX(Ten32, Hundred32);
	float32 LogTwoEight = Math::LogX(Two32, Eight32);
	return Math::IsNearlyEqual(LogTenHundred, float32(2.0)) && Math::IsNearlyEqual(LogTwoEight, float32(3.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_14-fmod
 * @summary is a nonzero divisor.
 * @topic Unreal
 */
/**
 * @function ObserveFmodNominal
 * @summary is a nonzero divisor.
 * @covers FMath.fmod
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveFmodNominal()
{
	float32 Five32 = 5.0;
	float32 Two32 = 2.0;
	float32 NegFive32 = -5.0;
	float32 Pos = Math::Fmod(Five32, Two32);
	float32 Neg = Math::Fmod(NegFive32, Two32);
	return Math::IsNearlyEqual(Pos, float32(1.0)) && Math::IsNearlyEqual(Neg, float32(-1.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_14-sin
 * @summary is a nonzero divisor.
 * @topic Unreal
 */
/**
 * @function ObserveSinNominal
 * @summary is a nonzero divisor.
 * @covers FMath.sin
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSinNominal()
{
	float32 Zero32 = 0.0;
	float32 HalfPi32 = float32(HALF_PI);
	float32 SinZero = Math::Sin(Zero32);
	float32 SinHalfPi = Math::Sin(HalfPi32);
	return Math::IsNearlyEqual(SinZero, float32(0.0)) && Math::IsNearlyEqual(SinHalfPi, float32(1.0), float32(KINDA_SMALL_NUMBER));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_15-sinh
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveSinhNominal
 * @summary Observe the container API.
 * @covers FMath.sinh
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Sinh(0); Cos(0)/Cos(PI); Acos(1)/Acos(0); Tan(0); Atan(1);
// Atan2(1,0); Sqrt(4); Pow(2,3); Rand and FRand samples.
// Expected observations: Float32 trig matches the float64 identities. Rand
// is nonnegative. FRand is in [0,1].
// Boundary/ownership: Random APIs are observed by range, not exact values.
// Angles are radians. Call Math::.
bool ObserveSinhNominal()
{
	float32 Zero32 = 0.0;
	float32 One32 = 1.0;
	float32 SinhZero = Math::Sinh(Zero32);
	float32 SinhOne = Math::Sinh(One32);
	return Math::IsNearlyEqual(SinhZero, float32(0.0)) && SinhOne > 0.0;
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_15-cos
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveCosNominal
 * @summary Angles are radians.
 * @covers FMath.cos
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveCosNominal()
{
	float32 Zero32 = 0.0;
	float32 Pi32 = float32(PI);
	float32 CosZero = Math::Cos(Zero32);
	float32 CosPi = Math::Cos(Pi32);
	return Math::IsNearlyEqual(CosZero, float32(1.0)) && Math::IsNearlyEqual(CosPi, float32(-1.0), float32(KINDA_SMALL_NUMBER));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_15-acos
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveAcosNominal
 * @summary Angles are radians.
 * @covers FMath.acos
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveAcosNominal()
{
	float32 One32 = 1.0;
	float32 Zero32 = 0.0;
	float32 AcosOne = Math::Acos(One32);
	float32 AcosZero = Math::Acos(Zero32);
	return Math::IsNearlyEqual(AcosOne, float32(0.0)) && Math::IsNearlyEqual(AcosZero, float32(HALF_PI), float32(KINDA_SMALL_NUMBER));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_15-tan
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveTanNominal
 * @summary Angles are radians.
 * @covers FMath.tan
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveTanNominal()
{
	float32 Zero32 = 0.0;
	float32 Quarter32 = float32(PI / 4.0);
	float32 TanZero = Math::Tan(Zero32);
	float32 TanQuarter = Math::Tan(Quarter32);
	return Math::IsNearlyEqual(TanZero, float32(0.0)) && Math::IsNearlyEqual(TanQuarter, float32(1.0), float32(KINDA_SMALL_NUMBER));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_15-atan
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveAtanNominal
 * @summary Angles are radians.
 * @covers FMath.atan
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveAtanNominal()
{
	float32 Zero32 = 0.0;
	float32 One32 = 1.0;
	float32 AtanZero = Math::Atan(Zero32);
	float32 AtanOne = Math::Atan(One32);
	return Math::IsNearlyEqual(AtanZero, float32(0.0)) && Math::IsNearlyEqual(AtanOne, float32(PI / 4.0), float32(KINDA_SMALL_NUMBER));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_15-atan-2
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveAtan2Nominal
 * @summary Angles are radians.
 * @covers FMath.atan-2
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveAtan2Nominal()
{
	float32 One32 = 1.0;
	float32 Zero32 = 0.0;
	float32 Atan2Y = Math::Atan2(One32, Zero32);
	float32 Atan2X = Math::Atan2(Zero32, One32);
	return Math::IsNearlyEqual(Atan2Y, float32(HALF_PI), float32(KINDA_SMALL_NUMBER)) && Math::IsNearlyEqual(Atan2X, float32(0.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_15-sqrt
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveSqrtNominal
 * @summary Angles are radians.
 * @covers FMath.sqrt
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSqrtNominal()
{
	float32 Four32 = 4.0;
	float32 Zero32 = 0.0;
	float32 SqrtFour = Math::Sqrt(Four32);
	float32 SqrtZero = Math::Sqrt(Zero32);
	return Math::IsNearlyEqual(SqrtFour, float32(2.0)) && Math::IsNearlyEqual(SqrtZero, float32(0.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_15-pow
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObservePowNominal
 * @summary Angles are radians.
 * @covers FMath.pow
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObservePowNominal()
{
	float32 Two32 = 2.0;
	float32 Three32 = 3.0;
	float32 Five32 = 5.0;
	float32 Zero32 = 0.0;
	float32 Eight = Math::Pow(Two32, Three32);
	float32 One = Math::Pow(Five32, Zero32);
	return Math::IsNearlyEqual(Eight, float32(8.0)) && Math::IsNearlyEqual(One, float32(1.0));
}
/** @end */
/**
 * @begin rand
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveRandNominal
 * @summary Angles are radians.
 * @covers FMath.rand
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveRandNominal()
{
	int32 First = Math::Rand();
	int32 Second = Math::Rand();
	return First >= 0 && Second >= 0;
}
/** @end */
/**
 * @begin f-rand
 * @summary Angles are radians.
 * @topic Unreal
 */
/**
 * @function ObserveFRandNominal
 * @summary Angles are radians.
 * @covers FMath.f-rand
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveFRandNominal()
{
	float32 First = Math::FRand();
	float32 Second = Math::FRand();
	return First >= 0.0 && First <= 1.0 && Second >= 0.0 && Second <= 1.0;
}
/** @end */
/**
 * @begin abs
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveAbsNominal
 * @summary Observe the container API.
 * @covers FMath.abs
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// and Square(0) is 0.
// Boundary/ownership: Sign(0) is 0. uint32 Square is unsigned. Call Math::.
bool ObserveAbsNominal()
{
	float64 AbsPos64 = Math::Abs(3.0);
	float64 AbsNeg64 = Math::Abs(-3.0);
	float64 AbsZero64 = Math::Abs(0.0);
	float32 Pos32 = 3.0;
	float32 Neg32 = -3.0;
	float32 Zero32 = 0.0;
	float32 AbsPos32 = Math::Abs(Pos32);
	float32 AbsNeg32 = Math::Abs(Neg32);
	float32 AbsZero32 = Math::Abs(Zero32);
	int32 AbsPosI = Math::Abs(int32(3));
	int32 AbsNegI = Math::Abs(int32(-3));
	int32 AbsZeroI = Math::Abs(int32(0));
	return AbsPos64 == 3.0 && AbsNeg64 == 3.0 && AbsZero64 == 0.0 && AbsPos32 == 3.0 && AbsNeg32 == 3.0 && AbsZero32 == 0.0 && AbsPosI == 3 && AbsNegI == 3 && AbsZeroI == 0;
}
/** @end */
/**
 * @begin sign
 * @summary Boundary/ownership: Sign(0) is 0.
 * @topic Unreal
 */
/**
 * @function ObserveSignNominal
 * @summary Boundary/ownership: Sign(0) is 0.
 * @covers FMath.sign
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSignNominal()
{
	float64 SignPos64 = Math::Sign(3.0);
	float64 SignNeg64 = Math::Sign(-3.0);
	float64 SignZero64 = Math::Sign(0.0);
	float32 Pos32 = 3.0;
	float32 Neg32 = -3.0;
	float32 Zero32 = 0.0;
	float32 SignPos32 = Math::Sign(Pos32);
	float32 SignNeg32 = Math::Sign(Neg32);
	float32 SignZero32 = Math::Sign(Zero32);
	int32 SignPosI = Math::Sign(int32(3));
	int32 SignNegI = Math::Sign(int32(-3));
	int32 SignZeroI = Math::Sign(int32(0));
	return SignPos64 == 1.0 && SignNeg64 == -1.0 && SignZero64 == 0.0 && SignPos32 == 1.0 && SignNeg32 == -1.0 && SignZero32 == 0.0 && SignPosI == 1 && SignNegI == -1 && SignZeroI == 0;
}
/** @end */
/**
 * @begin square
 * @summary Boundary/ownership: Sign(0) is 0.
 * @topic Unreal
 */
/**
 * @function ObserveSquareNominal
 * @summary Boundary/ownership: Sign(0) is 0.
 * @covers FMath.square
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSquareNominal()
{
	float64 Sq64 = Math::Square(3.0);
	float64 SqZero64 = Math::Square(0.0);
	float32 Three32 = 3.0;
	float32 Zero32 = 0.0;
	float32 Sq32 = Math::Square(Three32);
	float32 SqZero32 = Math::Square(Zero32);
	int32 SqI = Math::Square(int32(3));
	int32 SqNegI = Math::Square(int32(-3));
	uint32 SqU = Math::Square(uint32(3));
	return Sq64 == 9.0 && SqZero64 == 0.0 && Sq32 == 9.0 && SqZero32 == 0.0 && SqI == 9 && SqNegI == 9 && SqU == 9;
}
/** @end */
/**
 * @begin perlin-noise-1-d
 * @summary Observe FMath perlin noise 1 d behavior.
 * @topic Unreal
 */
/**
 * @function ObservePerlinNoise1DNominal
 * @summary Observe FMath perlin noise 1 d behavior.
 * @covers FMath.perlin-noise-1-d
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Noise at
// 0 and (1,2)/(1,2,3); GridSnap 5 onto 2 and 5 onto 0;
// segments (0,0)-(2,0) vs (1,-1)-(1,1); springs from 0 toward 10 / Identity
// toward 90 yaw with omitted and explicit mass; EaseIn 0-to-10 at 0/0.5/1
// with Exp 2.
// Expected observations: Perlin samples are finite. GridSnap(5,2) is 6 and
// Grid 0 leaves Location. Crossing segments intersect at (1,0,0). Springs
// move toward the target and mutate SpringState. EaseIn(0.5,2) is 2.5.
// Boundary/ownership: SpringState is an inout writeback. Mass defaults to 1.
// out_IntersectionPoint is written on success. Call Math::.
bool ObservePerlinNoise1DNominal()
{
	float32 Zero32 = 0.0;
	float32 One32 = 1.0;
	float32 SampleZero = Math::PerlinNoise1D(Zero32);
	float32 SampleOne = Math::PerlinNoise1D(One32);
	return Math::IsFinite(SampleZero) && Math::IsFinite(SampleOne);
}
/** @end */
/**
 * @begin perlin-noise-2-d
 * @summary out_IntersectionPoint is written on success.
 * @topic Unreal
 */
/**
 * @function ObservePerlinNoise2DNominal
 * @summary out_IntersectionPoint is written on success.
 * @covers FMath.perlin-noise-2-d
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Noise at

bool ObservePerlinNoise2DNominal()
{
	FVector2D Origin(0.0, 0.0);
	FVector2D Offset(1.0, 2.0);
	float32 SampleOrigin = Math::PerlinNoise2D(Origin);
	float32 SampleOffset = Math::PerlinNoise2D(Offset);
	return Math::IsFinite(SampleOrigin) && Math::IsFinite(SampleOffset);
}
/** @end */
/**
 * @begin perlin-noise-3-d
 * @summary out_IntersectionPoint is written on success.
 * @topic Unreal
 */
/**
 * @function ObservePerlinNoise3DNominal
 * @summary out_IntersectionPoint is written on success.
 * @covers FMath.perlin-noise-3-d
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Noise at

bool ObservePerlinNoise3DNominal()
{
	FVector Origin(0.0, 0.0, 0.0);
	FVector Offset(1.0, 2.0, 3.0);
	float32 SampleOrigin = Math::PerlinNoise3D(Origin);
	float32 SampleOffset = Math::PerlinNoise3D(Offset);
	return Math::IsFinite(SampleOrigin) && Math::IsFinite(SampleOffset);
}
/** @end */
/**
 * @begin grid-snap
 * @summary out_IntersectionPoint is written on success.
 * @topic Unreal
 */
/**
 * @function ObserveGridSnapNominal
 * @summary out_IntersectionPoint is written on success.
 * @covers FMath.grid-snap
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Noise at

bool ObserveGridSnapNominal()
{
	float64 Snap64 = Math::GridSnap(5.0, 2.0);
	float64 Unchanged64 = Math::GridSnap(5.0, 0.0);
	float32 Loc32 = 5.0;
	float32 Grid32 = 2.0;
	float32 Zero32 = 0.0;
	float32 Snap32 = Math::GridSnap(Loc32, Grid32);
	float32 Unchanged32 = Math::GridSnap(Loc32, Zero32);
	return Snap64 == 6.0 && Unchanged64 == 5.0 && Snap32 == 6.0 && Unchanged32 == 5.0;
}
/** @end */
/**
 * @begin segment-intersection-2-d
 * @summary out_IntersectionPoint is written on success.
 * @topic Unreal
 */
/**
 * @function ObserveSegmentIntersection2DNominal
 * @summary out_IntersectionPoint is written on success.
 * @covers FMath.segment-intersection-2-d
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Noise at

bool ObserveSegmentIntersection2DNominal()
{
	FVector Hit;
	bool bCrosses = Math::SegmentIntersection2D(
		FVector(0.0, 0.0, 0.0),
		FVector(2.0, 0.0, 0.0),
		FVector(1.0, -1.0, 0.0),
		FVector(1.0, 1.0, 0.0),
		Hit);
	FVector Miss;
	bool bMisses = Math::SegmentIntersection2D(
		FVector(0.0, 0.0, 0.0),
		FVector(1.0, 0.0, 0.0),
		FVector(0.0, 2.0, 0.0),
		FVector(1.0, 2.0, 0.0),
		Miss);
	bool bHitPoint = Hit.Equals(FVector(1.0, 0.0, 0.0), KINDA_SMALL_NUMBER);
	return bCrosses && bHitPoint && !bMisses;
}
/** @end */
/**
 * @begin float-spring-interp
 * @summary out_IntersectionPoint is written on success.
 * @topic Unreal
 */
/**
 * @function ObserveFloatSpringInterpNominal
 * @summary out_IntersectionPoint is written on success.
 * @covers FMath.float-spring-interp
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Noise at

bool ObserveFloatSpringInterpNominal()
{
	FFloatSpringState SpringState;
	float32 Current = 0.0;
	float32 Target = 10.0;
	float32 Stiffness = 100.0;
	float32 Damping = 1.0;
	float32 DeltaTime = 0.016;
	float32 Mass = 1.0;
	float32 TargetVelocityAmount = 1.0;
	float32 Stepped = Math::FloatSpringInterp(Current, Target, SpringState, Stiffness, Damping, DeltaTime);
	float32 SteppedAgain = Math::FloatSpringInterp(Stepped, Target, SpringState, Stiffness, Damping, DeltaTime, Mass, TargetVelocityAmount);
	bool bMovedToward = Stepped > 0.0 && Stepped < 10.0;
	bool bSecondStepFinite = Math::IsFinite(SteppedAgain);
	return bMovedToward && bSecondStepFinite;
}
/** @end */
/**
 * @begin vector-spring-interp
 * @summary out_IntersectionPoint is written on success.
 * @topic Unreal
 */
/**
 * @function ObserveVectorSpringInterpNominal
 * @summary out_IntersectionPoint is written on success.
 * @covers FMath.vector-spring-interp
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Noise at

bool ObserveVectorSpringInterpNominal()
{
	FVectorSpringState SpringState;
	FVector Current(0.0, 0.0, 0.0);
	FVector Target(10.0, 0.0, 0.0);
	float32 Stiffness = 100.0;
	float32 Damping = 1.0;
	float32 DeltaTime = 0.016;
	float32 Mass = 1.0;
	float32 TargetVelocityAmount = 1.0;
	FVector Stepped = Math::VectorSpringInterp(Current, Target, SpringState, Stiffness, Damping, DeltaTime);
	FVector SteppedAgain = Math::VectorSpringInterp(Stepped, Target, SpringState, Stiffness, Damping, DeltaTime, Mass, TargetVelocityAmount);
	bool bMovedToward = Stepped.X > 0.0 && Stepped.X < 10.0;
	bool bSecondStepFinite = Math::IsFinite(SteppedAgain.X);
	return bMovedToward && bSecondStepFinite;
}
/** @end */
/**
 * @begin quaternion-spring-interp
 * @summary out_IntersectionPoint is written on success.
 * @topic Unreal
 */
/**
 * @function ObserveQuaternionSpringInterpNominal
 * @summary out_IntersectionPoint is written on success.
 * @covers FMath.quaternion-spring-interp
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Noise at

bool ObserveQuaternionSpringInterpNominal()
{
	FQuaternionSpringState SpringState;
	FQuat Current = FQuat::Identity;
	FQuat Target = FQuat(FRotator(0.0, 90.0, 0.0));
	float32 Stiffness = 100.0;
	float32 Damping = 1.0;
	float32 DeltaTime = 0.016;
	float32 Mass = 1.0;
	float32 TargetVelocityAmount = 1.0;
	FQuat Stepped = Math::QuaternionSpringInterp(Current, Target, SpringState, Stiffness, Damping, DeltaTime);
	FQuat SteppedAgain = Math::QuaternionSpringInterp(Stepped, Target, SpringState, Stiffness, Damping, DeltaTime, Mass, TargetVelocityAmount);
	bool bMoved = !Stepped.Equals(Current, KINDA_SMALL_NUMBER);
	bool bSecondStepNormalized = SteppedAgain.IsNormalized();
	return bMoved && bSecondStepNormalized;
}
/** @end */
