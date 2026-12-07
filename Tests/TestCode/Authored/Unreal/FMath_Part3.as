/**
 * @version v1
 * @summary FMath fixture suite part 3 split from FMath.as.
 * @topic Unreal
 * @topic FMath
 */
/**
 * @begin ease-in
 * @summary out_IntersectionPoint is written on success.
 * @topic Unreal
 */
/**
 * @function ObserveEaseInNominal
 * @summary out_IntersectionPoint is written on success.
 * @covers FMath.ease-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Noise at

bool ObserveEaseInNominal()
{
	float64 Start = FMath::EaseIn(0.0, 10.0, 0.0, 2.0);
	float64 Mid = FMath::EaseIn(0.0, 10.0, 0.5, 2.0);
	float64 End = FMath::EaseIn(0.0, 10.0, 1.0, 2.0);
	return FMath::IsNearlyEqual(Start, 0.0) && FMath::IsNearlyEqual(Mid, 2.5) && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin ease-out
 * @summary scalars.
 * @topic Unreal
 */
/**
 * @function ObserveEaseOutNominal
 * @summary scalars.
 * @covers FMath.ease-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEaseOutNominal()
{
	float64 Start = FMath::EaseOut(0.0, 10.0, 0.0, 2.0);
	float64 Mid = FMath::EaseOut(0.0, 10.0, 0.5, 2.0);
	float64 End = FMath::EaseOut(0.0, 10.0, 1.0, 2.0);
	return FMath::IsNearlyEqual(Start, 0.0) && FMath::IsNearlyEqual(Mid, 7.5) && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin ease-in-out
 * @summary scalars.
 * @topic Unreal
 */
/**
 * @function ObserveEaseInOutNominal
 * @summary scalars.
 * @covers FMath.ease-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEaseInOutNominal()
{
	float64 Start = FMath::EaseInOut(0.0, 10.0, 0.0, 2.0);
	float64 Mid = FMath::EaseInOut(0.0, 10.0, 0.5, 2.0);
	float64 End = FMath::EaseInOut(0.0, 10.0, 1.0, 2.0);
	return FMath::IsNearlyEqual(Start, 0.0) && FMath::IsNearlyEqual(Mid, 5.0) && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin sinusoidal-in
 * @summary scalars.
 * @topic Unreal
 */
/**
 * @function ObserveSinusoidalInNominal
 * @summary scalars.
 * @covers FMath.sinusoidal-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSinusoidalInNominal()
{
	float64 Start = FMath::SinusoidalIn(0.0, 10.0, 0.0);
	float64 Mid = FMath::SinusoidalIn(0.0, 10.0, 0.5);
	float64 End = FMath::SinusoidalIn(0.0, 10.0, 1.0);
	return FMath::IsNearlyEqual(Start, 0.0) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin sinusoidal-out
 * @summary scalars.
 * @topic Unreal
 */
/**
 * @function ObserveSinusoidalOutNominal
 * @summary scalars.
 * @covers FMath.sinusoidal-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSinusoidalOutNominal()
{
	float64 Start = FMath::SinusoidalOut(0.0, 10.0, 0.0);
	float64 Mid = FMath::SinusoidalOut(0.0, 10.0, 0.5);
	float64 End = FMath::SinusoidalOut(0.0, 10.0, 1.0);
	return FMath::IsNearlyEqual(Start, 0.0) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin sinusoidal-in-out
 * @summary scalars.
 * @topic Unreal
 */
/**
 * @function ObserveSinusoidalInOutNominal
 * @summary scalars.
 * @covers FMath.sinusoidal-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSinusoidalInOutNominal()
{
	float64 Start = FMath::SinusoidalInOut(0.0, 10.0, 0.0);
	float64 Mid = FMath::SinusoidalInOut(0.0, 10.0, 0.5);
	float64 End = FMath::SinusoidalInOut(0.0, 10.0, 1.0);
	return FMath::IsNearlyEqual(Start, 0.0) && FMath::IsNearlyEqual(Mid, 5.0, KINDA_SMALL_NUMBER) && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin expo-in
 * @summary scalars.
 * @topic Unreal
 */
/**
 * @function ObserveExpoInNominal
 * @summary scalars.
 * @covers FMath.expo-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveExpoInNominal()
{
	float64 Start = FMath::ExpoIn(0.0, 10.0, 0.0);
	float64 Mid = FMath::ExpoIn(0.0, 10.0, 0.5);
	float64 End = FMath::ExpoIn(0.0, 10.0, 1.0);
	return FMath::IsNearlyEqual(Start, 0.0) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin expo-out
 * @summary scalars.
 * @topic Unreal
 */
/**
 * @function ObserveExpoOutNominal
 * @summary scalars.
 * @covers FMath.expo-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveExpoOutNominal()
{
	float64 Start = FMath::ExpoOut(0.0, 10.0, 0.0);
	float64 Mid = FMath::ExpoOut(0.0, 10.0, 0.5);
	float64 End = FMath::ExpoOut(0.0, 10.0, 1.0);
	return FMath::IsNearlyEqual(Start, 0.0) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin expo-in-out
 * @summary scalars.
 * @topic Unreal
 */
/**
 * @function ObserveExpoInOutNominal
 * @summary scalars.
 * @covers FMath.expo-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveExpoInOutNominal()
{
	float64 Start = FMath::ExpoInOut(0.0, 10.0, 0.0);
	float64 Mid = FMath::ExpoInOut(0.0, 10.0, 0.5);
	float64 End = FMath::ExpoInOut(0.0, 10.0, 1.0);
	return FMath::IsNearlyEqual(Start, 0.0) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin circular-in
 * @summary scalars.
 * @topic Unreal
 */
/**
 * @function ObserveCircularInNominal
 * @summary scalars.
 * @covers FMath.circular-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCircularInNominal()
{
	float64 Start = FMath::CircularIn(0.0, 10.0, 0.0);
	float64 Mid = FMath::CircularIn(0.0, 10.0, 0.5);
	float64 End = FMath::CircularIn(0.0, 10.0, 1.0);
	return FMath::IsNearlyEqual(Start, 0.0) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin circular-out
 * @summary scalars.
 * @topic Unreal
 */
/**
 * @function ObserveCircularOutNominal
 * @summary scalars.
 * @covers FMath.circular-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCircularOutNominal()
{
	float64 Start = FMath::CircularOut(0.0, 10.0, 0.0);
	float64 Mid = FMath::CircularOut(0.0, 10.0, 0.5);
	float64 End = FMath::CircularOut(0.0, 10.0, 1.0);
	return FMath::IsNearlyEqual(Start, 0.0) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin circular-in-out
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @topic Unreal
 */
/**
 * @function ObserveCircularInOutNominal
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @covers FMath.circular-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCircularInOutNominal()
{
	float64 Start = FMath::CircularInOut(0.0, 10.0, 0.0);
	float64 Mid = FMath::CircularInOut(0.0, 10.0, 0.5);
	float64 End = FMath::CircularInOut(0.0, 10.0, 1.0);
	return FMath::IsNearlyEqual(Start, 0.0) && FMath::IsNearlyEqual(Mid, 5.0, KINDA_SMALL_NUMBER) && FMath::IsNearlyEqual(End, 10.0);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_19-ease-in
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @topic Unreal
 */
/**
 * @function ObserveEaseInNominal
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @covers FMath.ease-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEaseInNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Exp = 2.0;
	float32 Start = FMath::EaseIn(A, B, Zero, Exp);
	float32 Mid = FMath::EaseIn(A, B, Half, Exp);
	float32 End = FMath::EaseIn(A, B, One, Exp);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && FMath::IsNearlyEqual(Mid, float32(2.5)) && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_19-ease-out
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @topic Unreal
 */
/**
 * @function ObserveEaseOutNominal
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @covers FMath.ease-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEaseOutNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Exp = 2.0;
	float32 Start = FMath::EaseOut(A, B, Zero, Exp);
	float32 Mid = FMath::EaseOut(A, B, Half, Exp);
	float32 End = FMath::EaseOut(A, B, One, Exp);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && FMath::IsNearlyEqual(Mid, float32(7.5)) && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_19-ease-in-out
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @topic Unreal
 */
/**
 * @function ObserveEaseInOutNominal
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @covers FMath.ease-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEaseInOutNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Exp = 2.0;
	float32 Start = FMath::EaseInOut(A, B, Zero, Exp);
	float32 Mid = FMath::EaseInOut(A, B, Half, Exp);
	float32 End = FMath::EaseInOut(A, B, One, Exp);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && FMath::IsNearlyEqual(Mid, float32(5.0)) && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_19-sinusoidal-in
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @topic Unreal
 */
/**
 * @function ObserveSinusoidalInNominal
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @covers FMath.sinusoidal-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSinusoidalInNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Start = FMath::SinusoidalIn(A, B, Zero);
	float32 Mid = FMath::SinusoidalIn(A, B, Half);
	float32 End = FMath::SinusoidalIn(A, B, One);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_19-sinusoidal-out
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @topic Unreal
 */
/**
 * @function ObserveSinusoidalOutNominal
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @covers FMath.sinusoidal-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSinusoidalOutNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Start = FMath::SinusoidalOut(A, B, Zero);
	float32 Mid = FMath::SinusoidalOut(A, B, Half);
	float32 End = FMath::SinusoidalOut(A, B, One);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_19-sinusoidal-in-out
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @topic Unreal
 */
/**
 * @function ObserveSinusoidalInOutNominal
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @covers FMath.sinusoidal-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSinusoidalInOutNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Start = FMath::SinusoidalInOut(A, B, Zero);
	float32 Mid = FMath::SinusoidalInOut(A, B, Half);
	float32 End = FMath::SinusoidalInOut(A, B, One);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && FMath::IsNearlyEqual(Mid, float32(5.0), float32(KINDA_SMALL_NUMBER)) && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_19-expo-in
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @topic Unreal
 */
/**
 * @function ObserveExpoInNominal
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @covers FMath.expo-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveExpoInNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Start = FMath::ExpoIn(A, B, Zero);
	float32 Mid = FMath::ExpoIn(A, B, Half);
	float32 End = FMath::ExpoIn(A, B, One);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_19-expo-out
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @topic Unreal
 */
/**
 * @function ObserveExpoOutNominal
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @covers FMath.expo-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveExpoOutNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Start = FMath::ExpoOut(A, B, Zero);
	float32 Mid = FMath::ExpoOut(A, B, Half);
	float32 End = FMath::ExpoOut(A, B, One);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_19-expo-in-out
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @topic Unreal
 */
/**
 * @function ObserveExpoInOutNominal
 * @summary Boundary/ownership: Overloads are selected by float32 locals.
 * @covers FMath.expo-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveExpoInOutNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Start = FMath::ExpoInOut(A, B, Zero);
	float32 Mid = FMath::ExpoInOut(A, B, Half);
	float32 End = FMath::ExpoInOut(A, B, One);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_20-circular-in
 * @summary Verify FMath FMath NamespaceAndGlobalFunctions 20 circular in behavior.
 * @topic Unreal
 */
/**
 * @function ObserveCircularInNominal
 * @summary values.
 * @covers FMath.circular-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCircularInNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Start = FMath::CircularIn(A, B, Zero);
	float32 Mid = FMath::CircularIn(A, B, Half);
	float32 End = FMath::CircularIn(A, B, One);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_20-circular-out
 * @summary Verify FMath FMath NamespaceAndGlobalFunctions 20 circular out behavior.
 * @topic Unreal
 */
/**
 * @function ObserveCircularOutNominal
 * @summary values.
 * @covers FMath.circular-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCircularOutNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Start = FMath::CircularOut(A, B, Zero);
	float32 Mid = FMath::CircularOut(A, B, Half);
	float32 End = FMath::CircularOut(A, B, One);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && Mid > 0.0 && Mid < 10.0 && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_20-circular-in-out
 * @summary Verify FMath FMath NamespaceAndGlobalFunctions 20 circular in out behavior.
 * @topic Unreal
 */
/**
 * @function ObserveCircularInOutNominal
 * @summary values.
 * @covers FMath.circular-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCircularInOutNominal()
{
	float32 A = 0.0;
	float32 B = 10.0;
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Start = FMath::CircularInOut(A, B, Zero);
	float32 Mid = FMath::CircularInOut(A, B, Half);
	float32 End = FMath::CircularInOut(A, B, One);
	return FMath::IsNearlyEqual(Start, float32(0.0)) && FMath::IsNearlyEqual(Mid, float32(5.0), float32(KINDA_SMALL_NUMBER)) && FMath::IsNearlyEqual(End, float32(10.0));
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_20-ease-in
 * @summary Verify FMath FMath NamespaceAndGlobalFunctions 20 ease in behavior.
 * @topic Unreal
 */
/**
 * @function ObserveEaseInNominal
 * @summary values.
 * @covers FMath.ease-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEaseInNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Exp = 2.0;
	FVector Start = FMath::EaseIn(A, B, Zero, Exp);
	FVector Mid = FMath::EaseIn(A, B, Half, Exp);
	FVector End = FMath::EaseIn(A, B, One, Exp);
	return Start.Equals(A) && FMath::IsNearlyEqual(Mid.X, 2.5) && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_20-ease-out
 * @summary Verify FMath FMath NamespaceAndGlobalFunctions 20 ease out behavior.
 * @topic Unreal
 */
/**
 * @function ObserveEaseOutNominal
 * @summary values.
 * @covers FMath.ease-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEaseOutNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Exp = 2.0;
	FVector Start = FMath::EaseOut(A, B, Zero, Exp);
	FVector Mid = FMath::EaseOut(A, B, Half, Exp);
	FVector End = FMath::EaseOut(A, B, One, Exp);
	return Start.Equals(A) && FMath::IsNearlyEqual(Mid.X, 7.5) && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_20-ease-in-out
 * @summary Verify FMath FMath NamespaceAndGlobalFunctions 20 ease in out behavior.
 * @topic Unreal
 */
/**
 * @function ObserveEaseInOutNominal
 * @summary values.
 * @covers FMath.ease-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEaseInOutNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	float32 Exp = 2.0;
	FVector Start = FMath::EaseInOut(A, B, Zero, Exp);
	FVector Mid = FMath::EaseInOut(A, B, Half, Exp);
	FVector End = FMath::EaseInOut(A, B, One, Exp);
	return Start.Equals(A) && FMath::IsNearlyEqual(Mid.X, 5.0) && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_20-sinusoidal-in
 * @summary Verify FMath FMath NamespaceAndGlobalFunctions 20 sinusoidal in behavior.
 * @topic Unreal
 */
/**
 * @function ObserveSinusoidalInNominal
 * @summary values.
 * @covers FMath.sinusoidal-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSinusoidalInNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	FVector Start = FMath::SinusoidalIn(A, B, Zero);
	FVector Mid = FMath::SinusoidalIn(A, B, Half);
	FVector End = FMath::SinusoidalIn(A, B, One);
	return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_20-sinusoidal-out
 * @summary Verify FMath FMath NamespaceAndGlobalFunctions 20 sinusoidal out behavior.
 * @topic Unreal
 */
/**
 * @function ObserveSinusoidalOutNominal
 * @summary values.
 * @covers FMath.sinusoidal-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSinusoidalOutNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	FVector Start = FMath::SinusoidalOut(A, B, Zero);
	FVector Mid = FMath::SinusoidalOut(A, B, Half);
	FVector End = FMath::SinusoidalOut(A, B, One);
	return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_20-sinusoidal-in-out
 * @summary Verify FMath FMath NamespaceAndGlobalFunctions 20 sinusoidal in out behavior.
 * @topic Unreal
 */
/**
 * @function ObserveSinusoidalInOutNominal
 * @summary values.
 * @covers FMath.sinusoidal-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSinusoidalInOutNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	FVector Start = FMath::SinusoidalInOut(A, B, Zero);
	FVector Mid = FMath::SinusoidalInOut(A, B, Half);
	FVector End = FMath::SinusoidalInOut(A, B, One);
	return Start.Equals(A) && FMath::IsNearlyEqual(Mid.X, 5.0, KINDA_SMALL_NUMBER) && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_20-expo-in
 * @summary Verify FMath FMath NamespaceAndGlobalFunctions 20 expo in behavior.
 * @topic Unreal
 */
/**
 * @function ObserveExpoInNominal
 * @summary values.
 * @covers FMath.expo-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveExpoInNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	FVector Start = FMath::ExpoIn(A, B, Zero);
	FVector Mid = FMath::ExpoIn(A, B, Half);
	FVector End = FMath::ExpoIn(A, B, One);
	return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_21-expo-out
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveExpoOutNominal
 * @summary Observe the container API.
 * @covers FMath.expo-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: FVector (0,0,0) to (10,0,0) at alpha 0/0.5/1; NormalizeToRange
// 5 and 15 over [0,10]; IntegerDivisionTrunc 7/3, -7/3, and unsigned 10/3;
// DivideBy 0 as the diagnostic companion.
// Expected observations: Vector endpoints match A and B. NormalizeToRange(5)
// is 0.5 and 15 is unclamped 1.5. 7/3 truncates to 2; -7/3 truncates toward
// zero to -2.
// Boundary/ownership: DivideBy must be nonzero; zero throws. Overflow of
// MIN integer is also rejected. Call FMath::, never FMath::.
bool ObserveExpoOutNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	FVector Start = FMath::ExpoOut(A, B, Zero);
	FVector Mid = FMath::ExpoOut(A, B, Half);
	FVector End = FMath::ExpoOut(A, B, One);
	return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_21-expo-in-out
 * @summary MIN integer is also rejected.
 * @topic Unreal
 */
/**
 * @function ObserveExpoInOutNominal
 * @summary MIN integer is also rejected.
 * @covers FMath.expo-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveExpoInOutNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	FVector Start = FMath::ExpoInOut(A, B, Zero);
	FVector Mid = FMath::ExpoInOut(A, B, Half);
	FVector End = FMath::ExpoInOut(A, B, One);
	return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_21-circular-in
 * @summary MIN integer is also rejected.
 * @topic Unreal
 */
/**
 * @function ObserveCircularInNominal
 * @summary MIN integer is also rejected.
 * @covers FMath.circular-in
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveCircularInNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	FVector Start = FMath::CircularIn(A, B, Zero);
	FVector Mid = FMath::CircularIn(A, B, Half);
	FVector End = FMath::CircularIn(A, B, One);
	return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_21-circular-out
 * @summary MIN integer is also rejected.
 * @topic Unreal
 */
/**
 * @function ObserveCircularOutNominal
 * @summary MIN integer is also rejected.
 * @covers FMath.circular-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveCircularOutNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	FVector Start = FMath::CircularOut(A, B, Zero);
	FVector Mid = FMath::CircularOut(A, B, Half);
	FVector End = FMath::CircularOut(A, B, One);
	return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
}
/** @end */
/**
 * @begin FMath-NamespaceAndGlobalFunctions_21-circular-in-out
 * @summary MIN integer is also rejected.
 * @topic Unreal
 */
/**
 * @function ObserveCircularInOutNominal
 * @summary MIN integer is also rejected.
 * @covers FMath.circular-in-out
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveCircularInOutNominal()
{
	FVector A(0.0, 0.0, 0.0);
	FVector B(10.0, 0.0, 0.0);
	float32 Zero = 0.0;
	float32 Half = 0.5;
	float32 One = 1.0;
	FVector Start = FMath::CircularInOut(A, B, Zero);
	FVector Mid = FMath::CircularInOut(A, B, Half);
	FVector End = FMath::CircularInOut(A, B, One);
	return Start.Equals(A) && FMath::IsNearlyEqual(Mid.X, 5.0, KINDA_SMALL_NUMBER) && End.Equals(B);
}
/** @end */
/**
 * @begin normalize-to-range
 * @summary MIN integer is also rejected.
 * @topic Unreal
 */
/**
 * @function ObserveNormalizeToRangeNominal
 * @summary MIN integer is also rejected.
 * @covers FMath.normalize-to-range
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveNormalizeToRangeNominal()
{
	float64 Mid = UKismetMathLibrary::NormalizeToRange(5.0, 0.0, 10.0);
	float64 Low = UKismetMathLibrary::NormalizeToRange(0.0, 0.0, 10.0);
	float64 High = UKismetMathLibrary::NormalizeToRange(15.0, 0.0, 10.0);
	float64 Degenerate = UKismetMathLibrary::NormalizeToRange(5.0, 3.0, 3.0);
	return FMath::IsNearlyEqual(Mid, 0.5) && FMath::IsNearlyEqual(Low, 0.0) && FMath::IsNearlyEqual(High, 1.5) && FMath::IsFinite(Degenerate);
}
/** @end */
/**
 * @begin integer-division-trunc
 * @summary MIN integer is also rejected.
 * @topic Unreal
 */
/**
 * @function ObserveIntegerDivisionTruncNominal
 * @summary MIN integer is also rejected.
 * @covers FMath.integer-division-trunc
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveIntegerDivisionTruncNominal()
{
	int32 Pos32 = FMath::IntegerDivisionTrunc(7, 3);
	int32 Neg32 = FMath::IntegerDivisionTrunc(-7, 3);
	int32 Exact32 = FMath::IntegerDivisionTrunc(9, 3);
	int64 Pos64 = FMath::IntegerDivisionTrunc(int64(7), int64(3));
	int64 Neg64 = FMath::IntegerDivisionTrunc(int64(-7), int64(3));
	uint32 PosU32 = FMath::IntegerDivisionTrunc(uint32(10), uint32(3));
	uint64 PosU64 = FMath::IntegerDivisionTrunc(uint64(10), uint64(3));
	return Pos32 == 2 && Neg32 == -2 && Exact32 == 3 && Pos64 == 2 && Neg64 == int64(-2) && PosU32 == 3 && PosU64 == uint64(3);
}
/** @end */
/**
 * @begin get-reflection-vector
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveGetReflectionVectorNominal
 * @summary Observe the container API.
 * @covers FMath.get-reflection-vector
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Direction (1,0,0) with unit normal (-1,0,0); 1 vs 1 and 1 vs 2;
// 0 and SMALL_NUMBER/2; 8/7/0/1; 0-to-90 degrees and 0-to-HALF_PI radians;
// a zero SurfaceNormal as the diagnostic companion.
// Expected observations: Reflection X is -1. Equal pairs are true; 1 vs 2 is
// false. Zero is nearly zero; 1 is not. 8 and 1 are powers of two; 7 and 0
// are not. 0-to-90 delta is 90 degrees.
// Boundary/ownership: Call FMath::, never FMath::. ErrorTolerance defaults to
// SMALL_NUMBER. Zero SurfaceNormal is a degenerate reflection.
bool ObserveGetReflectionVectorNominal()
{
	FVector Direction(1.0, 0.0, 0.0);
	FVector SurfaceNormal(-1.0, 0.0, 0.0);
	FVector Reflected = FMath::GetReflectionVector(Direction, SurfaceNormal);
	return Reflected.X == -1.0 && Reflected.Y == 0.0 && Reflected.Z == 0.0;
}
/** @end */
/**
 * @begin is-nearly-equal
 * @summary SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveIsNearlyEqualNominal
 * @summary SMALL_NUMBER.
 * @covers FMath.is-nearly-equal
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveIsNearlyEqualNominal()
{
	float64 Left64 = 1.0;
	float64 Right64 = 1.0;
	bool bEqual64Default = FMath::IsNearlyEqual(Left64, Right64);
	bool bEqual64Explicit = FMath::IsNearlyEqual(Left64, Right64, SMALL_NUMBER);
	bool bUnequal64 = FMath::IsNearlyEqual(Left64, 2.0);
	float64 Near64 = 1.0 + SMALL_NUMBER * 0.5;
	bool bTolerant64 = FMath::IsNearlyEqual(Left64, Near64);

	float32 Left32 = 1.0;
	float32 Right32 = 1.0;
	float32 Two32 = 2.0;
	float32 Tolerance32 = float32(SMALL_NUMBER);
	bool bEqual32Default = FMath::IsNearlyEqual(Left32, Right32);
	bool bEqual32Explicit = FMath::IsNearlyEqual(Left32, Right32, Tolerance32);
	bool bUnequal32 = FMath::IsNearlyEqual(Left32, Two32);
	return bEqual64Default && bEqual64Explicit && !bUnequal64 && bTolerant64 && bEqual32Default && bEqual32Explicit && !bUnequal32;
}
/** @end */
/**
 * @begin is-nearly-zero
 * @summary SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveIsNearlyZeroNominal
 * @summary SMALL_NUMBER.
 * @covers FMath.is-nearly-zero
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveIsNearlyZeroNominal()
{
	float64 Zero64 = 0.0;
	bool bZero64Default = FMath::IsNearlyZero(Zero64);
	bool bZero64Explicit = FMath::IsNearlyZero(Zero64, SMALL_NUMBER);
	bool bOne64 = FMath::IsNearlyZero(1.0);
	float64 Tiny64 = SMALL_NUMBER * 0.5;
	bool bTiny64 = FMath::IsNearlyZero(Tiny64);

	float32 Zero32 = 0.0;
	float32 One32 = 1.0;
	float32 Tolerance32 = float32(SMALL_NUMBER);
	bool bZero32Default = FMath::IsNearlyZero(Zero32);
	bool bZero32Explicit = FMath::IsNearlyZero(Zero32, Tolerance32);
	bool bOne32 = FMath::IsNearlyZero(One32);
	return bZero64Default && bZero64Explicit && !bOne64 && bTiny64 && bZero32Default && bZero32Explicit && !bOne32;
}
/** @end */
/**
 * @begin is-power-of-two
 * @summary SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveIsPowerOfTwoNominal
 * @summary SMALL_NUMBER.
 * @covers FMath.is-power-of-two
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveIsPowerOfTwoNominal()
{
	bool bEight = FMath::IsPowerOfTwo(8);
	bool bSeven = FMath::IsPowerOfTwo(7);
	bool bZero = FMath::IsPowerOfTwo(0);
	bool bOne = FMath::IsPowerOfTwo(1);
	bool bNegative = FMath::IsPowerOfTwo(-8);
	return bEight && !bSeven && !bZero && bOne && !bNegative;
}
/** @end */
/**
 * @begin find-delta-angle-degrees
 * @summary SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveFindDeltaAngleDegreesNominal
 * @summary SMALL_NUMBER.
 * @covers FMath.find-delta-angle-degrees
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveFindDeltaAngleDegreesNominal()
{
	float64 Delta90_64 = FMath::FindDeltaAngleDegrees(0.0, 90.0);
	float64 DeltaWrap64 = FMath::FindDeltaAngleDegrees(10.0, 350.0);
	bool bDegrees64 = FMath::IsNearlyEqual(Delta90_64, 90.0) && FMath::IsNearlyEqual(DeltaWrap64, -20.0);

	float32 Start32 = 0.0;
	float32 Target32 = 90.0;
	float32 Delta90_32 = FMath::FindDeltaAngleDegrees(Start32, Target32);
	float32 WrapStart32 = 10.0;
	float32 WrapTarget32 = 350.0;
	float32 DeltaWrap32 = FMath::FindDeltaAngleDegrees(WrapStart32, WrapTarget32);
	bool bDegrees32 = FMath::IsNearlyEqual(Delta90_32, float32(90.0)) && FMath::IsNearlyEqual(DeltaWrap32, float32(-20.0));
	return bDegrees64 && bDegrees32;
}
/** @end */
/**
 * @begin find-delta-angle-radians
 * @summary SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveFindDeltaAngleRadiansNominal
 * @summary SMALL_NUMBER.
 * @covers FMath.find-delta-angle-radians
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveFindDeltaAngleRadiansNominal()
{
	float64 DeltaHalfPi64 = FMath::FindDeltaAngleRadians(0.0, HALF_PI);
	bool bRadians64 = FMath::IsNearlyEqual(DeltaHalfPi64, HALF_PI);

	float32 Zero32 = 0.0;
	float32 HalfPi32 = float32(HALF_PI);
	float32 DeltaHalfPi32 = FMath::FindDeltaAngleRadians(Zero32, HalfPi32);
	bool bRadians32 = FMath::IsNearlyEqual(DeltaHalfPi32, HalfPi32);
	return bRadians64 && bRadians32;
}
/** @end */
/**
 * @begin is-within
 * @summary IsWithinInclusive Max is inclusive.
 * @topic Unreal
 */
/**
 * @function ObserveIsWithinNominal
 * @summary IsWithinInclusive Max is inclusive.
 * @covers FMath.is-within
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsWithinNominal()
{
	float64 Min64 = 0.0;
	float64 Max64 = 10.0;
	bool bInside64 = FMath::IsWithin(5.0, Min64, Max64);
	bool bLower64 = FMath::IsWithin(0.0, Min64, Max64);
	bool bUpper64 = FMath::IsWithin(10.0, Min64, Max64);
	bool bBelow64 = FMath::IsWithin(-1.0, Min64, Max64);

	float32 Min32 = 0.0;
	float32 Max32 = 10.0;
	float32 Five32 = 5.0;
	float32 Ten32 = 10.0;
	float32 Zero32 = 0.0;
	bool bInside32 = FMath::IsWithin(Five32, Min32, Max32);
	bool bUpper32 = FMath::IsWithin(Ten32, Min32, Max32);
	bool bLower32 = FMath::IsWithin(Zero32, Min32, Max32);

	int32 MinI = 0;
	int32 MaxI = 10;
	bool bInsideI = FMath::IsWithin(5, MinI, MaxI);
	bool bUpperI = FMath::IsWithin(10, MinI, MaxI);
	bool bLowerI = FMath::IsWithin(0, MinI, MaxI);
	return bInside64 && bLower64 && !bUpper64 && !bBelow64 && bInside32 && !bUpper32 && bLower32 && bInsideI && !bUpperI && bLowerI;
}
/** @end */
/**
 * @begin is-within-inclusive
 * @summary IsWithinInclusive Max is inclusive.
 * @topic Unreal
 */
/**
 * @function ObserveIsWithinInclusiveNominal
 * @summary IsWithinInclusive Max is inclusive.
 * @covers FMath.is-within-inclusive
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsWithinInclusiveNominal()
{
	float64 Min64 = 0.0;
	float64 Max64 = 10.0;
	bool bInside64 = FMath::IsWithinInclusive(5.0, Min64, Max64);
	bool bLower64 = FMath::IsWithinInclusive(0.0, Min64, Max64);
	bool bUpper64 = FMath::IsWithinInclusive(10.0, Min64, Max64);
	bool bBelow64 = FMath::IsWithinInclusive(-1.0, Min64, Max64);

	float32 Min32 = 0.0;
	float32 Max32 = 10.0;
	float32 Five32 = 5.0;
	float32 Ten32 = 10.0;
	float32 Zero32 = 0.0;
	bool bInside32 = FMath::IsWithinInclusive(Five32, Min32, Max32);
	bool bUpper32 = FMath::IsWithinInclusive(Ten32, Min32, Max32);
	bool bLower32 = FMath::IsWithinInclusive(Zero32, Min32, Max32);

	int32 MinI = 0;
	int32 MaxI = 10;
	bool bInsideI = FMath::IsWithinInclusive(5, MinI, MaxI);
	bool bUpperI = FMath::IsWithinInclusive(10, MinI, MaxI);
	bool bLowerI = FMath::IsWithinInclusive(0, MinI, MaxI);
	return bInside64 && bLower64 && bUpper64 && !bBelow64 && bInside32 && bUpper32 && bLower32 && bInsideI && bUpperI && bLowerI;
}
/** @end */
/**
 * @begin is-na-n
 * @summary IsWithinInclusive Max is inclusive.
 * @topic Unreal
 */
/**
 * @function ObserveIsNaNNominal
 * @summary IsWithinInclusive Max is inclusive.
 * @covers FMath.is-na-n
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsNaNNominal()
{
	float64 Nan64 = 0.0 / 0.0;
	float64 One64 = 1.0;
	float64 Inf64 = 1.0 / 0.0;
	bool bNan64 = FMath::IsNaN(Nan64);
	bool bOne64 = FMath::IsNaN(One64);
	bool bInf64 = FMath::IsNaN(Inf64);

	float32 Zero32 = 0.0;
	float32 Nan32 = Zero32 / Zero32;
	float32 One32 = 1.0;
	float32 Inf32 = One32 / Zero32;
	bool bNan32 = FMath::IsNaN(Nan32);
	bool bOne32 = FMath::IsNaN(One32);
	bool bInf32 = FMath::IsNaN(Inf32);
	return bNan64 && !bOne64 && !bInf64 && bNan32 && !bOne32 && !bInf32;
}
/** @end */
/**
 * @begin is-finite
 * @summary IsWithinInclusive Max is inclusive.
 * @topic Unreal
 */
/**
 * @function ObserveIsFiniteNominal
 * @summary IsWithinInclusive Max is inclusive.
 * @covers FMath.is-finite
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsFiniteNominal()
{
	float64 Nan64 = 0.0 / 0.0;
	float64 One64 = 1.0;
	float64 Inf64 = 1.0 / 0.0;
	bool bNan64 = FMath::IsFinite(Nan64);
	bool bOne64 = FMath::IsFinite(One64);
	bool bInf64 = FMath::IsFinite(Inf64);

	float32 Zero32 = 0.0;
	float32 Nan32 = Zero32 / Zero32;
	float32 One32 = 1.0;
	float32 Inf32 = One32 / Zero32;
	bool bNan32 = FMath::IsFinite(Nan32);
	bool bOne32 = FMath::IsFinite(One32);
	bool bInf32 = FMath::IsFinite(Inf32);
	return !bNan64 && bOne64 && !bInf64 && !bNan32 && bOne32 && !bInf32;
}
/** @end */
/**
 * @begin min
 * @summary Verify FMath min behavior.
 * @topic Unreal
 */
/**
 * @function ObserveMinNominal
 * @summary values.
 * @covers FMath.min
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveMinNominal()
{
	float64 Min64 = FMath::Min(3.0, -1.0);
	float64 Equal64 = FMath::Min(4.0, 4.0);
	float32 Three32 = 3.0;
	float32 Neg32 = -1.0;
	float32 Min32 = FMath::Min(Three32, Neg32);
	int32 MinI = FMath::Min(int32(3), int32(-1));
	uint32 MinU = FMath::Min(uint32(3), uint32(1));
	return Min64 == -1.0 && Equal64 == 4.0 && Min32 == -1.0 && MinI == -1 && MinU == 1;
}
/** @end */
/**
 * @begin max-3
 * @summary Verify FMath max 3 behavior.
 * @topic Unreal
 */
/**
 * @function ObserveMax3Nominal
 * @summary values.
 * @covers FMath.max-3
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveMax3Nominal()
{
	float64 Max3_64 = FMath::Max3(1.0, 5.0, 3.0);
	float64 Max3First64 = FMath::Max3(9.0, 1.0, 2.0);
	float32 A32 = 1.0;
	float32 B32 = 5.0;
	float32 C32 = 3.0;
	float32 Max3_32 = FMath::Max3(A32, B32, C32);
	return Max3_64 == 5.0 && Max3First64 == 9.0 && Max3_32 == 5.0;
}
/** @end */
/**
 * @begin max
 * @summary Verify FMath max behavior.
 * @topic Unreal
 */
/**
 * @function ObserveMaxNominal
 * @summary values.
 * @covers FMath.max
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveMaxNominal()
{
	float64 Max64 = FMath::Max(3.0, -1.0);
	float64 Equal64 = FMath::Max(4.0, 4.0);
	float32 Three32 = 3.0;
	float32 Neg32 = -1.0;
	float32 Max32 = FMath::Max(Three32, Neg32);
	int32 MaxI = FMath::Max(int32(3), int32(-1));
	uint32 MaxU = FMath::Max(uint32(3), uint32(1));
	return Max64 == 3.0 && Equal64 == 4.0 && Max32 == 3.0 && MaxI == 3 && MaxU == 3;
}
/** @end */
/**
 * @begin get-mapped-range-value-clamped
 * @summary FMath::.
 * @topic Unreal
 */
/**
 * @function ObserveGetMappedRangeValueClampedNominal
 * @summary FMath::.
 * @covers FMath.get-mapped-range-value-clamped
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetMappedRangeValueClampedNominal()
{
	FVector2D Input64(0.0, 10.0);
	FVector2D Output64(0.0, 100.0);
	float64 Mid64 = FMath::GetMappedRangeValueClamped(Input64, Output64, 5.0);
	float64 High64 = FMath::GetMappedRangeValueClamped(Input64, Output64, 15.0);
	float64 Low64 = FMath::GetMappedRangeValueClamped(Input64, Output64, -5.0);

	FVector2f Input32(0.0, 10.0);
	FVector2f Output32(0.0, 100.0);
	float32 Five32 = 5.0;
	float32 Fifteen32 = 15.0;
	float32 Mid32 = FMath::GetMappedRangeValueClamped(Input32, Output32, Five32);
	float32 High32 = FMath::GetMappedRangeValueClamped(Input32, Output32, Fifteen32);
	return Mid64 == 50.0 && High64 == 100.0 && Low64 == 0.0 && Mid32 == 50.0 && High32 == 100.0;
}
/** @end */
/**
 * @begin get-mapped-range-value-unclamped
 * @summary FMath::.
 * @topic Unreal
 */
/**
 * @function ObserveGetMappedRangeValueUnclampedNominal
 * @summary FMath::.
 * @covers FMath.get-mapped-range-value-unclamped
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetMappedRangeValueUnclampedNominal()
{
	FVector2D Input64(0.0, 10.0);
	FVector2D Output64(0.0, 100.0);
	float64 Mid64 = FMath::GetMappedRangeValueUnclamped(Input64, Output64, 5.0);
	float64 High64 = FMath::GetMappedRangeValueUnclamped(Input64, Output64, 15.0);
	float64 Low64 = FMath::GetMappedRangeValueUnclamped(Input64, Output64, -5.0);

	FVector2f Input32(0.0, 10.0);
	FVector2f Output32(0.0, 100.0);
	float32 Five32 = 5.0;
	float32 Fifteen32 = 15.0;
	float32 Mid32 = FMath::GetMappedRangeValueUnclamped(Input32, Output32, Five32);
	float32 High32 = FMath::GetMappedRangeValueUnclamped(Input32, Output32, Fifteen32);
	return Mid64 == 50.0 && High64 == 150.0 && Low64 == -50.0 && Mid32 == 50.0 && High32 == 150.0;
}
/** @end */
/**
 * @begin is-point-in-box
 * @summary FMath::.
 * @topic Unreal
 */
/**
 * @function ObserveIsPointInBoxNominal
 * @summary FMath::.
 * @covers FMath.is-point-in-box
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsPointInBoxNominal()
{
	FVector Origin;
	FVector Extent(1.0, 1.0, 1.0);
	bool bInside = UKismetMathLibrary::IsPointInBox(FVector(0.0, 0.0, 0.0), Origin, Extent);
	bool bOnFace = UKismetMathLibrary::IsPointInBox(FVector(1.0, 0.0, 0.0), Origin, Extent);
	bool bOutside = UKismetMathLibrary::IsPointInBox(FVector(2.0, 0.0, 0.0), Origin, Extent);
	return bInside && bOnFace && !bOutside;
}
/** @end */
/**
 * @begin is-point-in-box-with-transform
 * @summary FMath::.
 * @topic Unreal
 */
/**
 * @function ObserveIsPointInBoxWithTransformNominal
 * @summary FMath::.
 * @covers FMath.is-point-in-box-with-transform
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsPointInBoxWithTransformNominal()
{
	FTransform BoxWorldTransform = FTransform::Identity;
	FVector BoxExtent(1.0, 1.0, 1.0);
	bool bInside = UKismetMathLibrary::IsPointInBoxWithTransform(FVector(0.0, 0.0, 0.0), BoxWorldTransform, BoxExtent);
	bool bOnFace = UKismetMathLibrary::IsPointInBoxWithTransform(FVector(1.0, 0.0, 0.0), BoxWorldTransform, BoxExtent);
	bool bOutside = UKismetMathLibrary::IsPointInBoxWithTransform(FVector(2.0, 0.0, 0.0), BoxWorldTransform, BoxExtent);
	return bInside && bOnFace && !bOutside;
}
/** @end */
/**
 * @begin find-nearest-points-on-line-segments
 * @summary FMath::.
 * @topic Unreal
 */
/**
 * @function ObserveFindNearestPointsOnLineSegmentsNominal
 * @summary FMath::.
 * @covers FMath.find-nearest-points-on-line-segments
 * @inputs FMath values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveFindNearestPointsOnLineSegmentsNominal()
{
	FVector Segment1Point;
	FVector Segment2Point;
	UKismetMathLibrary::FindNearestPointsOnLineSegments(
		FVector(0.0, 0.0, 0.0),
		FVector(10.0, 0.0, 0.0),
		FVector(5.0, 5.0, 0.0),
		FVector(5.0, 10.0, 0.0),
		Segment1Point,
		Segment2Point);
	bool bSegment1 = Segment1Point.Equals(FVector(5.0, 0.0, 0.0), 0.001);
	bool bSegment2 = Segment2Point.Equals(FVector(5.0, 5.0, 0.0), 0.001);
	return bSegment1 && bSegment2;
}
/** @end */
