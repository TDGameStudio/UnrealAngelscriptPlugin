/**
 * @version v1
 * @summary FMath host API observes merged from Bindings leftovers.
 * @topic Unreal
 * @topic FMath
 */
/**
 * @begin asin
 * @summary never FMath::.
 * @topic Unreal
 */
/**
 * @function ObserveAsinNominal
 * @summary never FMath::.
 * @covers FMath.asin
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAsinNominal()
{
	float64 AsinZero64 = Math::Asin(0.0);
	float64 AsinOne64 = Math::Asin(1.0);
	float64 AsinNeg64 = Math::Asin(-1.0);
	float64 AsinHalf64 = Math::Asin(0.5);
	bool bAsin64 = Math::IsNearlyEqual(AsinZero64, 0.0) &&
		Math::IsNearlyEqual(AsinOne64, HALF_PI, KINDA_SMALL_NUMBER) &&
		Math::IsNearlyEqual(AsinNeg64, -HALF_PI, KINDA_SMALL_NUMBER) &&
		AsinHalf64 > 0.0 &&
		AsinHalf64 < HALF_PI;

	float32 Zero32 = 0.0;
	float32 One32 = 1.0;
	float32 Neg32 = -1.0;
	float32 Half32 = 0.5;
	float32 AsinZero32 = Math::Asin(Zero32);
	float32 AsinOne32 = Math::Asin(One32);
	float32 AsinNeg32 = Math::Asin(Neg32);
	float32 AsinHalf32 = Math::Asin(Half32);
	float32 HalfPi32 = float32(HALF_PI);
	bool bAsin32 = Math::IsNearlyEqual(AsinZero32, Zero32) &&
		Math::IsNearlyEqual(AsinOne32, HalfPi32, float32(KINDA_SMALL_NUMBER)) &&
		Math::IsNearlyEqual(AsinNeg32, -HalfPi32, float32(KINDA_SMALL_NUMBER)) &&
		AsinHalf32 > 0.0 &&
		AsinHalf32 < HalfPi32;
	return bAsin64 && bAsin32;
}
/** @end */
/**
 * @begin closest-point-on-infinite-line
 * @summary endpoints are not mutated.
 * @topic Unreal
 */
/**
 * @function ObserveClosestPointOnInfiniteLineNominal
 * @summary endpoints are not mutated.
 * @covers FMath.closest-point-on-infinite-line
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations: Interior closest

bool ObserveClosestPointOnInfiniteLineNominal()
{
	FVector LineStart(0.0, 0.0, 0.0);
	FVector LineEnd(10.0, 0.0, 0.0);
	FVector Interior = Math::ClosestPointOnInfiniteLine(LineStart, LineEnd, FVector(5.0, 5.0, 0.0));
	FVector PastEnd = Math::ClosestPointOnInfiniteLine(LineStart, LineEnd, FVector(15.0, 5.0, 0.0));
	FVector Repeated = Math::ClosestPointOnInfiniteLine(LineStart, LineEnd, FVector(15.0, 5.0, 0.0));
	return Interior.Equals(FVector(5.0, 0.0, 0.0), KINDA_SMALL_NUMBER) &&
		PastEnd.Equals(FVector(15.0, 0.0, 0.0), KINDA_SMALL_NUMBER) &&
		Repeated.Equals(PastEnd, KINDA_SMALL_NUMBER);
}
/** @end */
/**
 * @begin rand-helper
 * @summary Observe FMath rand helper behavior.
 * @topic Unreal
 */
/**
 * @function ObserveRandHelperNominal
 * @summary Observe FMath rand helper behavior.
 * @covers FMath.rand-helper
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// float;
// VRandCone axis (0,0,1) with half-angle PI/4 and the two-arg cone;
// circle radius 4; pulse time 0.25 at 1 Hz with omitted and explicit phase;
// zero DDir as the diagnostic companion.
// Expected observations: RandHelper is in [0, Max) and nonpositive Max
// returns 0. RandRange stays in [Min, Max]. VRand and VRandCone are unit
// length. Circle samples stay within Radius. Pulse is in [0, 1].
// Boundary/ownership: Results are random; observe range/unit-length/boolean,
// not exact values. DDir is expected to be normalized. Call Math::.
bool ObserveRandHelperNominal()
{
	int32 InRange = Math::RandHelper(10);
	int32 InRangeAgain = Math::RandHelper(10);
	int32 ZeroMax = Math::RandHelper(0);
	int32 NegativeMax = Math::RandHelper(-5);
	return InRange >= 0 && InRange < 10 &&
		InRangeAgain >= 0 && InRangeAgain < 10 &&
		ZeroMax == 0 &&
		NegativeMax == 0;
}
/** @end */
/**
 * @begin rand-range
 * @summary not exact values.
 * @topic Unreal
 */
/**
 * @function ObserveRandRangeNominal
 * @summary not exact values.
 * @covers FMath.rand-range
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// float;

bool ObserveRandRangeNominal()
{
	int32 IntSample = Math::RandRange(1, 5);
	int32 IntEqual = Math::RandRange(3, 3);
	float64 Min64 = 1.0;
	float64 Max64 = 5.0;
	float64 Float64Sample = Math::RandRange(Min64, Max64);
	float32 Min32 = 1.0;
	float32 Max32 = 5.0;
	float32 Float32Sample = Math::RandRange(Min32, Max32);
	return IntSample >= 1 && IntSample <= 5 &&
		IntEqual == 3 &&
		Float64Sample >= 1.0 && Float64Sample <= 5.0 &&
		Float32Sample >= 1.0 && Float32Sample <= 5.0;
}
/** @end */
/**
 * @begin rand-bool
 * @summary not exact values.
 * @topic Unreal
 */
/**
 * @function ObserveRandBoolNominal
 * @summary not exact values.
 * @covers FMath.rand-bool
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// float;

bool ObserveRandBoolNominal()
{
	int32 TrueCount = 0;
	if (Math::RandBool())
	{
		TrueCount += 1;
	}
	if (Math::RandBool())
	{
		TrueCount += 1;
	}
	if (Math::RandBool())
	{
		TrueCount += 1;
	}
	return TrueCount >= 0 && TrueCount <= 3;
}
/** @end */
/**
 * @begin v-rand
 * @summary not exact values.
 * @topic Unreal
 */
/**
 * @function ObserveVRandNominal
 * @summary not exact values.
 * @covers FMath.v-rand
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// float;

bool ObserveVRandNominal()
{
	FVector Unit = Math::VRand();
	FVector UnitAgain = Math::VRand();
	return Unit.IsNormalized() && UnitAgain.IsNormalized();
}
/** @end */
/**
 * @begin v-rand-cone
 * @summary not exact values.
 * @topic Unreal
 */
/**
 * @function ObserveVRandConeNominal
 * @summary not exact values.
 * @covers FMath.v-rand-cone
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// float;

bool ObserveVRandConeNominal()
{
	FVector Axis(0.0, 0.0, 1.0);
	float32 Horizontal = float32(HALF_PI * 0.5);
	float32 Vertical = float32(HALF_PI * 0.5);
	FVector Anisotropic = Math::VRandCone(Axis, Horizontal, Vertical);
	float32 HalfAngle = float32(HALF_PI);
	FVector Isotropic = Math::VRandCone(Axis, HalfAngle);
	float64 AnisotropicDot = Anisotropic.DotProduct(Axis);
	float64 IsotropicDot = Isotropic.DotProduct(Axis);
	return Anisotropic.IsNormalized() &&
		AnisotropicDot >= 0.0 &&
		Isotropic.IsNormalized() &&
		IsotropicDot >= -KINDA_SMALL_NUMBER;
}
/** @end */
/**
 * @begin rand-point-in-circle
 * @summary not exact values.
 * @topic Unreal
 */
/**
 * @function ObserveRandPointInCircleNominal
 * @summary not exact values.
 * @covers FMath.rand-point-in-circle
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// float;

bool ObserveRandPointInCircleNominal()
{
	float32 Radius = 4.0;
	FVector2D Inside = Math::RandPointInCircle(Radius);
	FVector2D InsideAgain = Math::RandPointInCircle(Radius);
	float32 ZeroRadius = 0.0;
	FVector2D Origin = Math::RandPointInCircle(ZeroRadius);
	return Inside.Size() <= 4.0 + KINDA_SMALL_NUMBER &&
		InsideAgain.Size() <= 4.0 + KINDA_SMALL_NUMBER &&
		Origin.Size() <= KINDA_SMALL_NUMBER;
}
/** @end */
/**
 * @begin make-pulsating-value
 * @summary not exact values.
 * @topic Unreal
 */
/**
 * @function ObserveMakePulsatingValueNominal
 * @summary not exact values.
 * @covers FMath.make-pulsating-value
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// float;

bool ObserveMakePulsatingValueNominal()
{
	float64 Time = 0.25;
	float32 Pulses = 1.0;
	float32 PulseDefault = Math::MakePulsatingValue(Time, Pulses);
	float32 Phase = 0.5;
	float32 PulsePhased = Math::MakePulsatingValue(Time, Pulses, Phase);
	float32 PulseZeroTime = Math::MakePulsatingValue(0.0, Pulses);
	return PulseDefault >= 0.0 && PulseDefault <= 1.0 &&
		PulsePhased >= 0.0 && PulsePhased <= 1.0 &&
		PulseZeroTime >= 0.0 && PulseZeroTime <= 1.0;
}
/** @end */
/**
 * @begin smooth-step
 * @summary FastAsin is an approximation.
 * @topic Unreal
 */
/**
 * @function ObserveSmoothStepNominal
 * @summary FastAsin is an approximation.
 * @covers FMath.smooth-step
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSmoothStepNominal()
{
	float64 Below64 = Math::SmoothStep(0.0, 1.0, -1.0);
	float64 Start64 = Math::SmoothStep(0.0, 1.0, 0.0);
	float64 Mid64 = Math::SmoothStep(0.0, 1.0, 0.5);
	float64 End64 = Math::SmoothStep(0.0, 1.0, 1.0);
	float64 Above64 = Math::SmoothStep(0.0, 1.0, 2.0);

	float32 A32 = 0.0;
	float32 B32 = 1.0;
	float32 BelowX32 = -1.0;
	float32 MidX32 = 0.5;
	float32 EndX32 = 1.0;
	float32 Below32 = Math::SmoothStep(A32, B32, BelowX32);
	float32 Start32 = Math::SmoothStep(A32, B32, A32);
	float32 Mid32 = Math::SmoothStep(A32, B32, MidX32);
	float32 End32 = Math::SmoothStep(A32, B32, EndX32);
	return Below64 == 0.0 && Start64 == 0.0 && Math::IsNearlyEqual(Mid64, 0.5) && End64 == 1.0 && Above64 == 1.0 &&
		Below32 == 0.0 && Start32 == 0.0 && Math::IsNearlyEqual(Mid32, float32(0.5)) && End32 == 1.0;
}
/** @end */
/**
 * @begin clamp
 * @summary FastAsin is an approximation.
 * @topic Unreal
 */
/**
 * @function ObserveClampNominal
 * @summary FastAsin is an approximation.
 * @covers FMath.clamp
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveClampNominal()
{
	float64 Low64 = Math::Clamp(-1.0, 0.0, 10.0);
	float64 Mid64 = Math::Clamp(5.0, 0.0, 10.0);
	float64 High64 = Math::Clamp(15.0, 0.0, 10.0);

	float32 Neg32 = -1.0;
	float32 MidX32 = 5.0;
	float32 HighX32 = 15.0;
	float32 Min32 = 0.0;
	float32 Max32 = 10.0;
	float32 Low32 = Math::Clamp(Neg32, Min32, Max32);
	float32 Mid32 = Math::Clamp(MidX32, Min32, Max32);
	float32 High32 = Math::Clamp(HighX32, Min32, Max32);

	int32 LowI = Math::Clamp(int32(-1), int32(0), int32(10));
	int32 MidI = Math::Clamp(int32(5), int32(0), int32(10));
	int32 HighI = Math::Clamp(int32(15), int32(0), int32(10));

	uint32 LowU = Math::Clamp(uint32(0), uint32(1), uint32(10));
	uint32 MidU = Math::Clamp(uint32(5), uint32(1), uint32(10));
	uint32 HighU = Math::Clamp(uint32(15), uint32(1), uint32(10));

	int64 Low64i = Math::Clamp(int64(-1), int64(0), int64(10));
	int64 Mid64i = Math::Clamp(int64(5), int64(0), int64(10));
	int64 High64i = Math::Clamp(int64(15), int64(0), int64(10));

	uint64 LowU64 = Math::Clamp(uint64(0), uint64(1), uint64(10));
	uint64 MidU64 = Math::Clamp(uint64(5), uint64(1), uint64(10));
	uint64 HighU64 = Math::Clamp(uint64(15), uint64(1), uint64(10));
	return Low64 == 0.0 && Mid64 == 5.0 && High64 == 10.0 &&
		Low32 == 0.0 && Mid32 == 5.0 && High32 == 10.0 &&
		LowI == 0 && MidI == 5 && HighI == 10 &&
		LowU == 1 && MidU == 5 && HighU == 10 &&
		Low64i == 0 && Mid64i == 5 && High64i == 10 &&
		LowU64 == 1 && MidU64 == 5 && HighU64 == 10;
}
/** @end */
/**
 * @begin fast-asin
 * @summary FastAsin is an approximation.
 * @topic Unreal
 */
/**
 * @function ObserveFastAsinNominal
 * @summary FastAsin is an approximation.
 * @covers FMath.fast-asin
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveFastAsinNominal()
{
	float64 FastZero64 = Math::FastAsin(0.0);
	float64 FastOne64 = Math::FastAsin(1.0);
	float32 Zero32 = 0.0;
	float32 One32 = 1.0;
	float32 FastZero32 = Math::FastAsin(Zero32);
	float32 FastOne32 = Math::FastAsin(One32);
	float32 HalfPi32 = float32(HALF_PI);
	return Math::IsNearlyEqual(FastZero64, 0.0, KINDA_SMALL_NUMBER) &&
		Math::IsNearlyEqual(FastOne64, HALF_PI, 0.01) &&
		Math::IsNearlyEqual(FastZero32, Zero32, float32(KINDA_SMALL_NUMBER)) &&
		Math::IsNearlyEqual(FastOne32, HalfPi32, float32(0.01));
}
/** @end */
/**
 * @begin radians-to-degrees
 * @summary ClampAngle uses wrapped degree bounds.
 * @topic Unreal
 */
/**
 * @function ObserveRadiansToDegreesNominal
 * @summary ClampAngle uses wrapped degree bounds.
 * @covers FMath.radians-to-degrees
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveRadiansToDegreesNominal()
{
	float64 Deg64 = Math::RadiansToDegrees(PI);
	float64 Zero64 = Math::RadiansToDegrees(0.0);
	float32 Pi32 = float32(PI);
	float32 Zero32 = 0.0;
	float32 Deg32 = Math::RadiansToDegrees(Pi32);
	float32 ZeroDeg32 = Math::RadiansToDegrees(Zero32);
	return Math::IsNearlyEqual(Deg64, 180.0) &&
		Zero64 == 0.0 &&
		Math::IsNearlyEqual(Deg32, float32(180.0), float32(KINDA_SMALL_NUMBER)) &&
		ZeroDeg32 == 0.0;
}
/** @end */
/**
 * @begin degrees-to-radians
 * @summary ClampAngle uses wrapped degree bounds.
 * @topic Unreal
 */
/**
 * @function ObserveDegreesToRadiansNominal
 * @summary ClampAngle uses wrapped degree bounds.
 * @covers FMath.degrees-to-radians
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveDegreesToRadiansNominal()
{
	float64 Rad64 = Math::DegreesToRadians(180.0);
	float64 Zero64 = Math::DegreesToRadians(0.0);
	float32 Deg32 = 180.0;
	float32 Zero32 = 0.0;
	float32 Rad32 = Math::DegreesToRadians(Deg32);
	float32 ZeroRad32 = Math::DegreesToRadians(Zero32);
	return Math::IsNearlyEqual(Rad64, PI) &&
		Zero64 == 0.0 &&
		Math::IsNearlyEqual(Rad32, float32(PI), float32(KINDA_SMALL_NUMBER)) &&
		ZeroRad32 == 0.0;
}
/** @end */
/**
 * @begin clamp-angle
 * @summary ClampAngle uses wrapped degree bounds.
 * @topic Unreal
 */
/**
 * @function ObserveClampAngleNominal
 * @summary ClampAngle uses wrapped degree bounds.
 * @covers FMath.clamp-angle
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveClampAngleNominal()
{
	float32 Angle32 = 0.0;
	float32 Min32 = -45.0;
	float32 Max32 = 45.0;
	float32 Inside32 = Math::ClampAngle(Angle32, Min32, Max32);
	float32 Wide32 = Math::ClampAngle(float32(90.0), Min32, Max32);
	float64 Inside64 = Math::ClampAngle(0.0, -45.0, 45.0);
	float64 Wide64 = Math::ClampAngle(90.0, -45.0, 45.0);
	return Math::IsNearlyEqual(Inside32, float32(0.0)) &&
		Wide32 >= -45.0 && Wide32 <= 45.0 &&
		Math::IsNearlyEqual(Inside64, 0.0) &&
		Wide64 >= -45.0 && Wide64 <= 45.0;
}
/** @end */
/**
 * @begin unwind-degrees
 * @summary ClampAngle uses wrapped degree bounds.
 * @topic Unreal
 */
/**
 * @function ObserveUnwindDegreesNominal
 * @summary ClampAngle uses wrapped degree bounds.
 * @covers FMath.unwind-degrees
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveUnwindDegreesNominal()
{
	float64 Unwound64 = Math::UnwindDegrees(270.0);
	float64 Negative64 = Math::UnwindDegrees(-270.0);
	float64 Small64 = Math::UnwindDegrees(45.0);
	float32 Unwound32 = Math::UnwindDegrees(float32(270.0));
	float32 Negative32 = Math::UnwindDegrees(float32(-270.0));
	float32 Small32 = Math::UnwindDegrees(float32(45.0));
	return Math::IsNearlyEqual(Unwound64, -90.0) &&
		Math::IsNearlyEqual(Negative64, 90.0) &&
		Math::IsNearlyEqual(Small64, 45.0) &&
		Math::IsNearlyEqual(Unwound32, float32(-90.0)) &&
		Math::IsNearlyEqual(Negative32, float32(90.0)) &&
		Math::IsNearlyEqual(Small32, float32(45.0));
}
/** @end */
/**
 * @begin unwind-radians
 * @summary ClampAngle uses wrapped degree bounds.
 * @topic Unreal
 */
/**
 * @function ObserveUnwindRadiansNominal
 * @summary ClampAngle uses wrapped degree bounds.
 * @covers FMath.unwind-radians
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveUnwindRadiansNominal()
{
	float64 Unwound64 = Math::UnwindRadians(3.0 * PI);
	float64 Small64 = Math::UnwindRadians(HALF_PI);
	float32 ThreePi32 = float32(3.0 * PI);
	float32 HalfPi32 = float32(HALF_PI);
	float32 Unwound32 = Math::UnwindRadians(ThreePi32);
	float32 Small32 = Math::UnwindRadians(HalfPi32);
	return Unwound64 >= -PI && Unwound64 <= PI &&
		Math::IsNearlyEqual(Small64, HALF_PI) &&
		Unwound32 >= -float32(PI) && Unwound32 <= float32(PI) &&
		Math::IsNearlyEqual(Small32, HalfPi32, float32(KINDA_SMALL_NUMBER));
}
/** @end */
/**
 * @begin lerp-stable
 * @summary are new values.
 * @topic Unreal
 */
/**
 * @function ObserveLerpStableNominal
 * @summary are new values.
 * @covers FMath.lerp-stable
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveLerpStableNominal()
{
	float64 Start64 = Math::LerpStable(0.0, 10.0, 0.0);
	float64 Mid64 = Math::LerpStable(0.0, 10.0, 0.5);
	float64 End64 = Math::LerpStable(0.0, 10.0, 1.0);
	float64 Extra64 = Math::LerpStable(0.0, 10.0, 2.0);

	float32 A32 = 0.0;
	float32 B32 = 10.0;
	float32 Zero32 = 0.0;
	float32 Half32 = 0.5;
	float32 One32 = 1.0;
	float32 Two32 = 2.0;
	float32 Start32 = Math::LerpStable(A32, B32, Zero32);
	float32 Mid32 = Math::LerpStable(A32, B32, Half32);
	float32 End32 = Math::LerpStable(A32, B32, One32);
	float32 Extra32 = Math::LerpStable(A32, B32, Two32);
	return Start64 == 0.0 && Mid64 == 5.0 && End64 == 10.0 && Extra64 == 20.0 && Start32 == 0.0 && Mid32 == 5.0 && End32 == 10.0 && Extra32 == 20.0;
}
/** @end */
/**
 * @begin lerp
 * @summary are new values.
 * @topic Unreal
 */
/**
 * @function ObserveLerpNominal
 * @summary are new values.
 * @covers FMath.lerp
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveLerpNominal()
{
	float64 Start64 = Math::Lerp(0.0, 10.0, 0.0);
	float64 Mid64 = Math::Lerp(0.0, 10.0, 0.5);
	float64 End64 = Math::Lerp(0.0, 10.0, 1.0);
	float64 Extra64 = Math::Lerp(0.0, 10.0, 2.0);

	float32 A32 = 0.0;
	float32 B32 = 10.0;
	float32 Zero32 = 0.0;
	float32 Half32 = 0.5;
	float32 One32 = 1.0;
	float32 Start32 = Math::Lerp(A32, B32, Zero32);
	float32 Mid32 = Math::Lerp(A32, B32, Half32);
	float32 End32 = Math::Lerp(A32, B32, One32);

	FVector FromV(0.0, 0.0, 0.0);
	FVector ToV(10.0, 0.0, 0.0);
	FVector MidV = Math::Lerp(FromV, ToV, 0.5);
	FVector StartV = Math::Lerp(FromV, ToV, 0.0);

	FVector2D From2D(0.0, 0.0);
	FVector2D To2D(10.0, 10.0);
	FVector2D Mid2D = Math::Lerp(From2D, To2D, 0.5);

	FVector3f From3f(0.0, 0.0, 0.0);
	FVector3f To3f(10.0, 0.0, 0.0);
	FVector3f Mid3f = Math::Lerp(From3f, To3f, Half32);

	FVector2f From2f(0.0, 0.0);
	FVector2f To2f(10.0, 10.0);
	FVector2f Mid2f = Math::Lerp(From2f, To2f, Half32);

	FLinearColor MidColor = Math::Lerp(FLinearColor::White, FLinearColor::Black, Half32);
	bool bScalar = Start64 == 0.0 && Mid64 == 5.0 && End64 == 10.0 && Extra64 == 20.0 && Start32 == 0.0 && Mid32 == 5.0 && End32 == 10.0;
	bool bVector = MidV.X == 5.0 && StartV.X == 0.0 && Mid2D.X == 5.0 && Mid3f.X == 5.0 && Mid2f.X == 5.0;
	bool bColor = MidColor.R > 0.0 && MidColor.R < 1.0;
	return bScalar && bVector && bColor;
}
/** @end */
/**
 * @begin v-lerp
 * @summary are new values.
 * @topic Unreal
 */
/**
 * @function ObserveVLerpNominal
 * @summary are new values.
 * @covers FMath.v-lerp
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveVLerpNominal()
{
	FVector From(0.0, 0.0, 0.0);
	FVector To(10.0, 20.0, 30.0);
	FVector Alpha(0.0, 0.5, 1.0);
	FVector Mixed = Math::VLerp(From, To, Alpha);
	FVector ZeroAlpha = Math::VLerp(From, To, FVector(0.0, 0.0, 0.0));
	bool bPerAxis = Mixed.X == 0.0 && Mixed.Y == 10.0 && Mixed.Z == 30.0;
	bool bZeroStaysFrom = ZeroAlpha.X == 0.0 && ZeroAlpha.Y == 0.0 && ZeroAlpha.Z == 0.0;
	return bPerAxis && bZeroStaysFrom;
}
/** @end */
/**
 * @begin cubic-interp
 * @summary are new FQuat/FQuat4f values.
 * @topic Unreal
 */
/**
 * @function ObserveCubicInterpNominal
 * @summary are new FQuat/FQuat4f values.
 * @covers FMath.cubic-interp
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCubicInterpNominal()
{
	float64 P0_64 = 0.0;
	float64 P1_64 = 1.0;
	float64 T0_64 = 0.0;
	float64 T1_64 = 0.0;
	float64 Start64 = Math::CubicInterp(P0_64, T0_64, P1_64, T1_64, 0.0);
	float64 Mid64 = Math::CubicInterp(P0_64, T0_64, P1_64, T1_64, 0.5);
	float64 End64 = Math::CubicInterp(P0_64, T0_64, P1_64, T1_64, 1.0);

	FVector VP0(0.0, 0.0, 0.0);
	FVector VP1(10.0, 0.0, 0.0);
	FVector VT;
	float64 Alpha64 = 0.5;
	FVector VMid64 = Math::CubicInterp(VP0, VT, VP1, VT, Alpha64);
	FVector VStart64 = Math::CubicInterp(VP0, VT, VP1, VT, 0.0);

	FQuat QP0 = FQuat::Identity;
	FQuat QP1 = FQuat(FRotator(0.0, 90.0, 0.0));
	FQuat QT = FQuat::Identity;
	FQuat QStart64 = Math::CubicInterp(QP0, QT, QP1, QT, 0.0);
	FQuat QEnd64 = Math::CubicInterp(QP0, QT, QP1, QT, 1.0);

	float32 P0_32 = 0.0;
	float32 P1_32 = 1.0;
	float32 T0_32 = 0.0;
	float32 T1_32 = 0.0;
	float32 Zero32 = 0.0;
	float32 Half32 = 0.5;
	float32 One32 = 1.0;
	float32 Start32 = Math::CubicInterp(P0_32, T0_32, P1_32, T1_32, Zero32);
	float32 Mid32 = Math::CubicInterp(P0_32, T0_32, P1_32, T1_32, Half32);
	float32 End32 = Math::CubicInterp(P0_32, T0_32, P1_32, T1_32, One32);

	FVector VMid32 = Math::CubicInterp(VP0, VT, VP1, VT, Half32);
	FQuat QStart32 = Math::CubicInterp(QP0, QT, QP1, QT, Zero32);

	FVector3f P0_3f(0.0, 0.0, 0.0);
	FVector3f P1_3f(10.0, 0.0, 0.0);
	FVector3f T3f;
	FVector3f Mid3f = Math::CubicInterp(P0_3f, T3f, P1_3f, T3f, Half32);

	FQuat4f Q4P0 = FQuat4f::Identity;
	FQuat4f Q4P1 = FQuat4f(FRotator3f(0.0, 90.0, 0.0));
	FQuat4f Q4T = FQuat4f::Identity;
	FQuat4f Q4Start = Math::CubicInterp(Q4P0, Q4T, Q4P1, Q4T, Zero32);
	FQuat4f Q4End = Math::CubicInterp(Q4P0, Q4T, Q4P1, Q4T, One32);

	bool bScalar = Start64 == 0.0 && Math::IsNearlyEqual(Mid64, 0.5) && End64 == 1.0 && Start32 == 0.0 && Math::IsNearlyEqual(Mid32, float32(0.5)) && End32 == 1.0;
	bool bVector = VStart64.X == 0.0 && Math::IsNearlyEqual(VMid64.X, 5.0) && Math::IsNearlyEqual(VMid32.X, 5.0) && Mid3f.X == 5.0;
	bool bQuat = QStart64.IsIdentity() && QEnd64.Equals(QP1, KINDA_SMALL_NUMBER) && QStart32.IsIdentity() && Q4Start.IsIdentity() && Q4End.Equals(Q4P1, float32(KINDA_SMALL_NUMBER));
	return bScalar && bVector && bQuat;
}
/** @end */
/**
 * @begin cubic-interp-derivative
 * @summary are new FQuat/FQuat4f values.
 * @topic Unreal
 */
/**
 * @function ObserveCubicInterpDerivativeNominal
 * @summary are new FQuat/FQuat4f values.
 * @covers FMath.cubic-interp-derivative
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCubicInterpDerivativeNominal()
{
	float64 P0_64 = 0.0;
	float64 P1_64 = 1.0;
	float64 T0_64 = 0.0;
	float64 T1_64 = 0.0;
	float64 DerivStart64 = Math::CubicInterpDerivative(P0_64, T0_64, P1_64, T1_64, 0.0);
	float64 DerivMid64 = Math::CubicInterpDerivative(P0_64, T0_64, P1_64, T1_64, 0.5);

	FVector VP0(0.0, 0.0, 0.0);
	FVector VP1(10.0, 0.0, 0.0);
	FVector VT;
	FVector DerivStartV = Math::CubicInterpDerivative(VP0, VT, VP1, VT, 0.0);
	FVector DerivMidV = Math::CubicInterpDerivative(VP0, VT, VP1, VT, 0.5);
	bool bScalar = Math::IsNearlyEqual(DerivStart64, 0.0, KINDA_SMALL_NUMBER) && Math::IsFinite(DerivMid64);
	bool bVector = DerivStartV.IsNearlyZero() && Math::IsFinite(DerivMidV.X);
	return bScalar && bVector;
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_06-cubic-interp-derivative
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveCubicInterpDerivativeNominal
 * @summary Call Math::.
 * @covers FMath.cubic-interp-derivative
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCubicInterpDerivativeNominal()
{
	FRotator RP0 = FRotator::ZeroRotator;
	FRotator RP1(0.0, 90.0, 0.0);
	FRotator RT = FRotator::ZeroRotator;
	FRotator DerivR64 = Math::CubicInterpDerivative(RP0, RT, RP1, RT, 0.0);
	FRotator DerivR64Mid = Math::CubicInterpDerivative(RP0, RT, RP1, RT, 0.5);

	float32 P0_32 = 0.0;
	float32 P1_32 = 1.0;
	float32 T0_32 = 0.0;
	float32 T1_32 = 0.0;
	float32 Zero32 = 0.0;
	float32 Half32 = 0.5;
	float32 DerivS32 = Math::CubicInterpDerivative(P0_32, T0_32, P1_32, T1_32, Zero32);
	float32 DerivM32 = Math::CubicInterpDerivative(P0_32, T0_32, P1_32, T1_32, Half32);

	FVector VP0(0.0, 0.0, 0.0);
	FVector VP1(10.0, 0.0, 0.0);
	FVector VT;
	FVector DerivV32 = Math::CubicInterpDerivative(VP0, VT, VP1, VT, Zero32);
	FRotator DerivR32 = Math::CubicInterpDerivative(RP0, RT, RP1, RT, Zero32);

	FVector3f P0_3f(0.0, 0.0, 0.0);
	FVector3f P1_3f(10.0, 0.0, 0.0);
	FVector3f T3f;
	FVector3f Deriv3f = Math::CubicInterpDerivative(P0_3f, T3f, P1_3f, T3f, Zero32);

	FRotator3f R3P0 = FRotator3f::ZeroRotator;
	FRotator3f R3P1(0.0, 90.0, 0.0);
	FRotator3f R3T = FRotator3f::ZeroRotator;
	FRotator3f DerivR3 = Math::CubicInterpDerivative(R3P0, R3T, R3P1, R3T, Zero32);

	bool bRot64 = Math::IsFinite(DerivR64.Yaw) && Math::IsFinite(DerivR64Mid.Yaw);
	bool bScalar32 = Math::IsNearlyEqual(DerivS32, Zero32, float32(KINDA_SMALL_NUMBER)) && Math::IsFinite(DerivM32);
	bool bRest = DerivV32.IsNearlyZero() && Math::IsFinite(DerivR32.Yaw) && Math::IsFinite(Deriv3f.X) && Math::IsFinite(DerivR3.Yaw);
	return bRot64 && bScalar32 && bRest;
}
/** @end */
/**
 * @begin v-interp-normal-rotation-to
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveVInterpNormalRotationToNominal
 * @summary Call Math::.
 * @covers FMath.v-interp-normal-rotation-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveVInterpNormalRotationToNominal()
{
	FVector Current(1.0, 0.0, 0.0);
	FVector Target(0.0, 1.0, 0.0);
	FVector Rotated = Math::VInterpNormalRotationTo(Current, Target, 1.0, 90.0);
	FVector Unmoved = Math::VInterpNormalRotationTo(Current, Target, 0.0, 90.0);
	bool bReachedTarget = Rotated.Equals(Target, KINDA_SMALL_NUMBER);
	bool bZeroDeltaStays = Unmoved.Equals(Current, KINDA_SMALL_NUMBER);
	return bReachedTarget && bZeroDeltaStays;
}
/** @end */
/**
 * @begin v-interp-constant-to
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveVInterpConstantToNominal
 * @summary Call Math::.
 * @covers FMath.v-interp-constant-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveVInterpConstantToNominal()
{
	FVector Current(0.0, 0.0, 0.0);
	FVector Target(10.0, 0.0, 0.0);
	FVector Stepped = Math::VInterpConstantTo(Current, Target, 0.5, 4.0);
	FVector Snapped = Math::VInterpConstantTo(Current, Target, 0.5, 0.0);
	FVector Arrived = Math::VInterpConstantTo(Target, Target, 0.5, 4.0);
	bool bMovedTwo = Stepped.Equals(FVector(2.0, 0.0, 0.0), KINDA_SMALL_NUMBER);
	bool bSpeedZeroSnaps = Snapped.Equals(Target, KINDA_SMALL_NUMBER);
	bool bAtTarget = Arrived.Equals(Target, KINDA_SMALL_NUMBER);
	return bMovedTwo && bSpeedZeroSnaps && bAtTarget;
}
/** @end */
/**
 * @begin v-interp-to
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveVInterpToNominal
 * @summary Call Math::.
 * @covers FMath.v-interp-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveVInterpToNominal()
{
	FVector Current(0.0, 0.0, 0.0);
	FVector Target(10.0, 0.0, 0.0);
	FVector Eased = Math::VInterpTo(Current, Target, 0.1, 1.0);
	FVector Snapped = Math::VInterpTo(Current, Target, 0.1, 0.0);
	bool bBetween = Eased.X > 0.0 && Eased.X < 10.0;
	bool bSpeedZeroSnaps = Snapped.Equals(Target, KINDA_SMALL_NUMBER);
	return bBetween && bSpeedZeroSnaps;
}
/** @end */
/**
 * @begin vector-2-d-interp-constant-to
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveVector2DInterpConstantToNominal
 * @summary Call Math::.
 * @covers FMath.vector-2-d-interp-constant-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveVector2DInterpConstantToNominal()
{
	FVector2D Current(0.0, 0.0);
	FVector2D Target(10.0, 0.0);
	FVector2D Stepped = Math::Vector2DInterpConstantTo(Current, Target, 0.5, 4.0);
	FVector2D Snapped = Math::Vector2DInterpConstantTo(Current, Target, 0.5, 0.0);
	bool bMovedTwo = Math::IsNearlyEqual(Stepped.X, 2.0) && Math::IsNearlyEqual(Stepped.Y, 0.0);
	bool bSpeedZeroSnaps = Math::IsNearlyEqual(Snapped.X, 10.0);
	return bMovedTwo && bSpeedZeroSnaps;
}
/** @end */
/**
 * @begin vector-2-d-interp-to
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveVector2DInterpToNominal
 * @summary Call Math::.
 * @covers FMath.vector-2-d-interp-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveVector2DInterpToNominal()
{
	FVector2D Current(0.0, 0.0);
	FVector2D Target(10.0, 0.0);
	FVector2D Eased = Math::Vector2DInterpTo(Current, Target, 0.1, 1.0);
	FVector2D Snapped = Math::Vector2DInterpTo(Current, Target, 0.1, 0.0);
	bool bBetween = Eased.X > 0.0 && Eased.X < 10.0;
	bool bSpeedZeroSnaps = Math::IsNearlyEqual(Snapped.X, 10.0);
	return bBetween && bSpeedZeroSnaps;
}
/** @end */
/**
 * @begin r-interp-constant-to
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveRInterpConstantToNominal
 * @summary Call Math::.
 * @covers FMath.r-interp-constant-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveRInterpConstantToNominal()
{
	FRotator Current = FRotator::ZeroRotator;
	FRotator Target(0.0, 90.0, 0.0);
	FRotator Stepped = Math::RInterpConstantTo(Current, Target, 0.5, 40.0);
	FRotator Snapped = Math::RInterpConstantTo(Current, Target, 0.5, 0.0);
	bool bMovedToward = Stepped.Yaw > 0.0 && Stepped.Yaw <= 90.0;
	bool bSpeedZeroSnaps = Snapped.Equals(Target, KINDA_SMALL_NUMBER);
	return bMovedToward && bSpeedZeroSnaps;
}
/** @end */
/**
 * @begin r-interp-to
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveRInterpToNominal
 * @summary Call Math::.
 * @covers FMath.r-interp-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveRInterpToNominal()
{
	FRotator Current = FRotator::ZeroRotator;
	FRotator Target(0.0, 90.0, 0.0);
	FRotator Eased = Math::RInterpTo(Current, Target, 0.1, 1.0);
	FRotator Snapped = Math::RInterpTo(Current, Target, 0.1, 0.0);
	bool bMovedToward = Eased.Yaw > 0.0 && Eased.Yaw < 90.0;
	bool bSpeedZeroSnaps = Snapped.Equals(Target, KINDA_SMALL_NUMBER);
	return bMovedToward && bSpeedZeroSnaps;
}
/** @end */
/**
 * @begin rotator-from-axis-and-angle
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveRotatorFromAxisAndAngleNominal
 * @summary Call Math::.
 * @covers FMath.rotator-from-axis-and-angle
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveRotatorFromAxisAndAngleNominal()
{
	FVector Axis(0.0, 0.0, 1.0);
	FRotator Yaw90 = Math::RotatorFromAxisAndAngle(Axis, 90.0);
	FRotator Zero = Math::RotatorFromAxisAndAngle(Axis, 0.0);
	bool bYawNear90 = Math::IsNearlyEqual(Math::Abs(Yaw90.Yaw), 90.0, KINDA_SMALL_NUMBER);
	bool bZeroAngle = Zero.Equals(FRotator::ZeroRotator, KINDA_SMALL_NUMBER);
	return bYawNear90 && bZeroAngle;
}
/** @end */
/**
 * @begin random-point-in-bounding-box
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveRandomPointInBoundingBoxNominal
 * @summary Call Math::.
 * @covers FMath.random-point-in-bounding-box
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveRandomPointInBoundingBoxNominal()
{
	FVector Center(0.0, 0.0, 0.0);
	FVector HalfSize(1.0, 1.0, 1.0);
	FVector Sample = Math::RandomPointInBoundingBox(Center, HalfSize);
	FVector SampleAgain = Math::RandomPointInBoundingBox(Center, HalfSize);
	bool bInside = Sample.X >= -1.0 && Sample.X <= 1.0 && Sample.Y >= -1.0 && Sample.Y <= 1.0 && Sample.Z >= -1.0 && Sample.Z <= 1.0;
	bool bAgainInside = SampleAgain.X >= -1.0 && SampleAgain.X <= 1.0 && SampleAgain.Y >= -1.0 && SampleAgain.Y <= 1.0 && SampleAgain.Z >= -1.0 && SampleAgain.Z <= 1.0;
	return bInside && bAgainInside;
}
/** @end */
/**
 * @begin random-rotator
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveRandomRotatorNominal
 * @summary Call Math::.
 * @covers FMath.random-rotator
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveRandomRotatorNominal()
{
	FRotator WithRoll = Math::RandomRotator(true);
	FRotator WithoutRoll = Math::RandomRotator(false);
	bool bWithRollFinite = Math::IsFinite(WithRoll.Pitch) && Math::IsFinite(WithRoll.Yaw) && Math::IsFinite(WithRoll.Roll);
	bool bRollHeldZero = Math::IsNearlyEqual(WithoutRoll.Roll, 0.0);
	return bWithRollFinite && bRollHeldZero;
}
/** @end */
/**
 * @begin q-interp-constant-to
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveQInterpConstantToNominal
 * @summary Call Math::.
 * @covers FMath.q-interp-constant-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveQInterpConstantToNominal()
{
	FQuat Current = FQuat::Identity;
	FQuat Target = FQuat(FRotator(0.0, 90.0, 0.0));
	FQuat Stepped = Math::QInterpConstantTo(Current, Target, 0.5, 40.0);
	FQuat Snapped = Math::QInterpConstantTo(Current, Target, 0.5, 0.0);
	FQuat4f Current4 = FQuat4f::Identity;
	FQuat4f Target4 = FQuat4f(FRotator3f(0.0, 90.0, 0.0));
	FQuat4f Stepped4 = Math::QInterpConstantTo(Current4, Target4, 0.5, 40.0);
	FQuat4f Snapped4 = Math::QInterpConstantTo(Current4, Target4, 0.5, 0.0);
	bool bMoved = !Stepped.Equals(Current, KINDA_SMALL_NUMBER);
	bool bSnapped = Snapped.Equals(Target, KINDA_SMALL_NUMBER);
	bool bMoved4 = !Stepped4.Equals(Current4, float32(KINDA_SMALL_NUMBER));
	bool bSnapped4 = Snapped4.Equals(Target4, float32(KINDA_SMALL_NUMBER));
	return bMoved && bSnapped && bMoved4 && bSnapped4;
}
/** @end */
/**
 * @begin q-interp-to
 * @summary Call Math::.
 * @topic Unreal
 */
/**
 * @function ObserveQInterpToNominal
 * @summary Call Math::.
 * @covers FMath.q-interp-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveQInterpToNominal()
{
	FQuat Current = FQuat::Identity;
	FQuat Target = FQuat(FRotator(0.0, 90.0, 0.0));
	FQuat Eased = Math::QInterpTo(Current, Target, 0.1, 1.0);
	FQuat Snapped = Math::QInterpTo(Current, Target, 0.1, 0.0);
	FQuat4f Current4 = FQuat4f::Identity;
	FQuat4f Target4 = FQuat4f(FRotator3f(0.0, 90.0, 0.0));
	FQuat4f Eased4 = Math::QInterpTo(Current4, Target4, 0.1, 1.0);
	FQuat4f Snapped4 = Math::QInterpTo(Current4, Target4, 0.1, 0.0);
	bool bMoved = !Eased.Equals(Current, KINDA_SMALL_NUMBER);
	bool bSnapped = Snapped.Equals(Target, KINDA_SMALL_NUMBER);
	bool bMoved4 = !Eased4.Equals(Current4, float32(KINDA_SMALL_NUMBER));
	bool bSnapped4 = Snapped4.Equals(Target4, float32(KINDA_SMALL_NUMBER));
	return bMoved && bSnapped && bMoved4 && bSnapped4;
}
/** @end */
/**
 * @begin f-interp-constant-to
 * @summary Verify FMath f interp constant to behavior.
 * @topic Unreal
 */
/**
 * @function ObserveFInterpConstantToNominal
 * @summary to Target.
 * @covers FMath.f-interp-constant-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// to Target. Nearby sphere intersects; far sphere does not.
// Ray hits (0,0,0).
// Boundary/ownership: RadiusSquared is the squared radius. Call Math::.
bool ObserveFInterpConstantToNominal()
{
	float32 Current32 = 0.0;
	float32 Target32 = 10.0;
	float32 Dt32 = 0.5;
	float32 Speed32 = 4.0;
	float32 ZeroSpeed32 = 0.0;
	float32 Stepped32 = Math::FInterpConstantTo(Current32, Target32, Dt32, Speed32);
	float32 Snapped32 = Math::FInterpConstantTo(Current32, Target32, Dt32, ZeroSpeed32);
	float64 Current64 = 0.0;
	float64 Target64 = 10.0;
	float64 Dt64 = 0.5;
	float64 Speed64 = 4.0;
	float64 ZeroSpeed64 = 0.0;
	float64 Stepped64 = Math::FInterpConstantTo(Current64, Target64, Dt64, Speed64);
	float64 Snapped64 = Math::FInterpConstantTo(Current64, Target64, Dt64, ZeroSpeed64);
	return Math::IsNearlyEqual(Stepped32, float32(2.0)) && Math::IsNearlyEqual(Snapped32, float32(10.0)) && Math::IsNearlyEqual(Stepped64, 2.0) && Math::IsNearlyEqual(Snapped64, 10.0);
}
/** @end */
/**
 * @begin f-interp-to
 * @summary Boundary/ownership: RadiusSquared is the squared radius.
 * @topic Unreal
 */
/**
 * @function ObserveFInterpToNominal
 * @summary Boundary/ownership: RadiusSquared is the squared radius.
 * @covers FMath.f-interp-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// to Target. Nearby sphere intersects; far sphere does not.

bool ObserveFInterpToNominal()
{
	float32 Current32 = 0.0;
	float32 Target32 = 10.0;
	float32 Dt32 = 0.1;
	float32 Speed32 = 1.0;
	float32 ZeroSpeed32 = 0.0;
	float32 Eased32 = Math::FInterpTo(Current32, Target32, Dt32, Speed32);
	float32 Snapped32 = Math::FInterpTo(Current32, Target32, Dt32, ZeroSpeed32);
	float64 Current64 = 0.0;
	float64 Target64 = 10.0;
	float64 Dt64 = 0.1;
	float64 Speed64 = 1.0;
	float64 ZeroSpeed64 = 0.0;
	float64 Eased64 = Math::FInterpTo(Current64, Target64, Dt64, Speed64);
	float64 Snapped64 = Math::FInterpTo(Current64, Target64, Dt64, ZeroSpeed64);
	bool bBetween32 = Eased32 > 0.0 && Eased32 < 10.0;
	bool bBetween64 = Eased64 > 0.0 && Eased64 < 10.0;
	return bBetween32 && Math::IsNearlyEqual(Snapped32, float32(10.0)) && bBetween64 && Math::IsNearlyEqual(Snapped64, 10.0);
}
/** @end */
/**
 * @begin c-interp-to
 * @summary Boundary/ownership: RadiusSquared is the squared radius.
 * @topic Unreal
 */
/**
 * @function ObserveCInterpToNominal
 * @summary Boundary/ownership: RadiusSquared is the squared radius.
 * @covers FMath.c-interp-to
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// to Target. Nearby sphere intersects; far sphere does not.

bool ObserveCInterpToNominal()
{
	FLinearColor Current = FLinearColor::White;
	FLinearColor Target = FLinearColor::Black;
	float32 Dt = 0.1;
	float32 Speed = 1.0;
	float32 ZeroSpeed = 0.0;
	FLinearColor Eased = Math::CInterpTo(Current, Target, Dt, Speed);
	FLinearColor Snapped = Math::CInterpTo(Current, Target, Dt, ZeroSpeed);
	bool bMoved = Eased.R < 1.0 && Eased.R > 0.0;
	bool bSpeedZeroSnaps = Snapped.Equals(Target);
	return bMoved && bSpeedZeroSnaps;
}
/** @end */
/**
 * @begin sphere-aabb-intersection
 * @summary Boundary/ownership: RadiusSquared is the squared radius.
 * @topic Unreal
 */
/**
 * @function ObserveSphereAABBIntersectionNominal
 * @summary Boundary/ownership: RadiusSquared is the squared radius.
 * @covers FMath.sphere-aabb-intersection
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// to Target. Nearby sphere intersects; far sphere does not.

bool ObserveSphereAABBIntersectionNominal()
{
	FBox NearBox(FVector(-0.5, -0.5, -0.5), FVector(0.5, 0.5, 0.5));
	FBox FarBox(FVector(10.0, 10.0, 10.0), FVector(11.0, 11.0, 11.0));
	bool bCenterHits = Math::SphereAABBIntersection(FVector(0.0, 0.0, 0.0), 1.0, NearBox);
	bool bCenterMisses = Math::SphereAABBIntersection(FVector(0.0, 0.0, 0.0), 1.0, FarBox);
	FSphere NearSphere(FVector(0.0, 0.0, 0.0), 1.0);
	bool bSphereHits = Math::SphereAABBIntersection(NearSphere, NearBox);
	bool bSphereMisses = Math::SphereAABBIntersection(NearSphere, FarBox);

	FBox3f NearBox3(FVector3f(-0.5, -0.5, -0.5), FVector3f(0.5, 0.5, 0.5));
	FBox3f FarBox3(FVector3f(10.0, 10.0, 10.0), FVector3f(11.0, 11.0, 11.0));
	float32 RadiusSq32 = 1.0;
	bool bCenterHits3 = Math::SphereAABBIntersection(FVector3f(0.0, 0.0, 0.0), RadiusSq32, NearBox3);
	bool bCenterMisses3 = Math::SphereAABBIntersection(FVector3f(0.0, 0.0, 0.0), RadiusSq32, FarBox3);
	FSphere3f NearSphere3(FVector3f(0.0, 0.0, 0.0), 1.0);
	bool bSphereHits3 = Math::SphereAABBIntersection(NearSphere3, NearBox3);
	bool bSphereMisses3 = Math::SphereAABBIntersection(NearSphere3, FarBox3);
	return bCenterHits && !bCenterMisses && bSphereHits && !bSphereMisses && bCenterHits3 && !bCenterMisses3 && bSphereHits3 && !bSphereMisses3;
}
/** @end */
/**
 * @begin ray-plane-intersection
 * @summary Boundary/ownership: RadiusSquared is the squared radius.
 * @topic Unreal
 */
/**
 * @function ObserveRayPlaneIntersectionNominal
 * @summary Boundary/ownership: RadiusSquared is the squared radius.
 * @covers FMath.ray-plane-intersection
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// to Target. Nearby sphere intersects; far sphere does not.

bool ObserveRayPlaneIntersectionNominal()
{
	FPlane Plane(FVector(0.0, 0.0, 0.0), FVector(0.0, 0.0, 1.0));
	FVector Hit = Math::RayPlaneIntersection(FVector(0.0, 0.0, 1.0), FVector(0.0, 0.0, -1.0), Plane);
	FVector Parallel = Math::RayPlaneIntersection(FVector(0.0, 0.0, 1.0), FVector(1.0, 0.0, 0.0), Plane);
	bool bHitOrigin = Hit.Equals(FVector(0.0, 0.0, 0.0), KINDA_SMALL_NUMBER);
	bool bParallelFinite = Math::IsFinite(Parallel.X);
	return bHitOrigin && bParallelFinite;
}
/** @end */
/**
 * @begin line-plane-intersection
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveLinePlaneIntersectionNominal
 * @summary Observe the container API.
 * @covers FMath.line-plane-intersection
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Line (0,0,1)-(0,0,-1) vs Z=0 plane; segment along +X through a
// unit sphere; box [-1,1] with StartToEnd (4,0,0); 45-degree cone radius 10;
// 1.9 and -1.9.
// Expected observations: Plane hit is (0,0,0). The X-axis segment hits the
// unit sphere and the box. A miss along (0,1,0) from (2,2,2) is false. Cone
// sphere radius is positive. TruncToInt(1.9) is 1 and TruncToInt(-1.9) is -1.
// Boundary/ownership: StartToEnd is precomputed End-Start. ConeDirection is
// expected to be normalized. Call Math::.
bool ObserveLinePlaneIntersectionNominal()
{
	FVector Point1(0.0, 0.0, 1.0);
	FVector Point2(0.0, 0.0, -1.0);
	FVector Origin(0.0, 0.0, 0.0);
	FVector Normal(0.0, 0.0, 1.0);
	FVector HitFromNormal = Math::LinePlaneIntersection(Point1, Point2, Origin, Normal);
	FPlane Plane(Origin, Normal);
	FVector HitFromPlane = Math::LinePlaneIntersection(Point1, Point2, Plane);
	FVector3f P1_3f(0.0, 0.0, 1.0);
	FVector3f P2_3f(0.0, 0.0, -1.0);
	FVector3f Origin3f(0.0, 0.0, 0.0);
	FVector3f Normal3f(0.0, 0.0, 1.0);
	FVector3f Hit3f = Math::LinePlaneIntersection(P1_3f, P2_3f, Origin3f, Normal3f);
	return HitFromNormal.Equals(Origin, KINDA_SMALL_NUMBER) && HitFromPlane.Equals(Origin, KINDA_SMALL_NUMBER) && Math::IsNearlyEqual(Hit3f.Z, float32(0.0), float32(KINDA_SMALL_NUMBER));
}
/** @end */
/**
 * @begin line-sphere-intersection
 * @summary expected to be normalized.
 * @topic Unreal
 */
/**
 * @function ObserveLineSphereIntersectionNominal
 * @summary expected to be normalized.
 * @covers FMath.line-sphere-intersection
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveLineSphereIntersectionNominal()
{
	float32 Length3f = 4.0;
	float32 Radius3f = 1.0;
	float32 MissLength3f = 1.0;
	bool bHit3f = Math::LineSphereIntersection(FVector3f(-2.0, 0.0, 0.0), FVector3f(1.0, 0.0, 0.0), Length3f, FVector3f(0.0, 0.0, 0.0), Radius3f);
	bool bMiss3f = Math::LineSphereIntersection(FVector3f(2.0, 2.0, 2.0), FVector3f(0.0, 1.0, 0.0), MissLength3f, FVector3f(0.0, 0.0, 0.0), Radius3f);
	bool bHit64 = Math::LineSphereIntersection(FVector(-2.0, 0.0, 0.0), FVector(1.0, 0.0, 0.0), 4.0, FVector(0.0, 0.0, 0.0), 1.0);
	bool bMiss64 = Math::LineSphereIntersection(FVector(2.0, 2.0, 2.0), FVector(0.0, 1.0, 0.0), 1.0, FVector(0.0, 0.0, 0.0), 1.0);
	return bHit3f && !bMiss3f && bHit64 && !bMiss64;
}
/** @end */
/**
 * @begin line-box-intersection
 * @summary expected to be normalized.
 * @topic Unreal
 */
/**
 * @function ObserveLineBoxIntersectionNominal
 * @summary expected to be normalized.
 * @covers FMath.line-box-intersection
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveLineBoxIntersectionNominal()
{
	FBox Box(FVector(-1.0, -1.0, -1.0), FVector(1.0, 1.0, 1.0));
	FVector Start(-2.0, 0.0, 0.0);
	FVector End(2.0, 0.0, 0.0);
	FVector StartToEnd = End - Start;
	bool bHits = Math::LineBoxIntersection(Box, Start, End, StartToEnd);
	FVector MissStart(2.0, 2.0, 2.0);
	FVector MissEnd(3.0, 2.0, 2.0);
	FVector MissDelta = MissEnd - MissStart;
	bool bMisses = Math::LineBoxIntersection(Box, MissStart, MissEnd, MissDelta);
	return bHits && !bMisses;
}
/** @end */
/**
 * @begin compute-bounding-sphere-for-cone
 * @summary expected to be normalized.
 * @topic Unreal
 */
/**
 * @function ObserveComputeBoundingSphereForConeNominal
 * @summary expected to be normalized.
 * @covers FMath.compute-bounding-sphere-for-cone
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveComputeBoundingSphereForConeNominal()
{
	FVector ConeOrigin(0.0, 0.0, 0.0);
	FVector ConeDirection(1.0, 0.0, 0.0);
	float64 Half = HALF_PI * 0.5;
	FSphere Bound = Math::ComputeBoundingSphereForCone(ConeOrigin, ConeDirection, 10.0, Math::Cos(Half), Math::Sin(Half));
	FVector3f Origin3f(0.0, 0.0, 0.0);
	FVector3f Dir3f(1.0, 0.0, 0.0);
	float32 Half32 = float32(Half);
	float32 Radius32 = 10.0;
	FSphere3f Bound3 = Math::ComputeBoundingSphereForCone(Origin3f, Dir3f, Radius32, Math::Cos(Half32), Math::Sin(Half32));
	return Bound.W > 0.0 && Bound3.W > 0.0;
}
/** @end */
