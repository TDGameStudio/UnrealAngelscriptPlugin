/**
 * @summary FTimespan host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, TimeAndGuid, GameTest, JIT
 */

/**
 * @begin container-api
 * @summary Observe the container API.
 */
// FTimespan Value(int32 Hours, int32 Minutes, int32 Seconds);
// FTimespan Value(int32 Days, int32 Hours, int32 Minutes, int32 Seconds);
// FTimespan Value(int32 Days, int32 Hours, int32 Minutes, int32 Seconds, int32 FractionNano);
// bool bLess = Span < Other; bool bGreater = Span > Other;
// Inputs: Ticks 0, (1,2,3), (1,1,2,3), nanosecond 100, and 1h vs 2h.
// Expected observations: Tick 0 is zero. HMS constructor stores 1 hour.
// Day constructor stores 1 day. 1h < 2h is true; 2h > 1h is true.
// Boundary/ownership: Construction produces a value type. FractionNano is
// sub-second nanoseconds added to the duration.
bool ObserveValueNominal()
{
	FTimespan FromTicks(0);
	FTimespan FromHms(1, 2, 3);
	FTimespan FromDays(1, 1, 2, 3);
	FTimespan FromNano(0, 0, 0, 0, 100);
	return FromTicks.IsZero() && FromHms.GetHours() == 1 && FromHms.GetMinutes() == 2 && FromHms.GetSeconds() == 3 && FromDays.GetDays() == 1 && FromDays.GetHours() == 1 && FromNano.GetFractionNano() == 100;
}
/** @end */

/**
 * @begin ordering
 * @summary sub-second nanoseconds added to the duration.
 * @topic Deferred
 */
//

bool ObserveOrderingNominal()
{
	FTimespan OneHour = FTimespan::FromHours(1.0);
	FTimespan TwoHours = FTimespan::FromHours(2.0);
	return (OneHour < TwoHours) && !(TwoHours < OneHour) && (TwoHours > OneHour) && !(OneHour > TwoHours);
}
/** @end */

/**
 * @begin assignment
 * @summary Compound assignment mutates Span only.
 */
bool ObserveAssignmentNominal()
{
	FTimespan Span = FTimespan::FromHours(1.0);
	FTimespan Other = FTimespan::FromMinutes(30.0);
	FTimespan Sum = Span + Other;
	FTimespan Original = Span;
	FTimespan Negated = -Span;
	return Sum.GetTotalMinutes() == 90.0 && Negated.GetTotalHours() == -1.0 && Original.GetTotalHours() == 1.0;
}
/** @end */

/**
 * @begin add-assign
 * @summary Compound assignment mutates Span only.
 */
bool ObserveAddAssignNominal()
{
	FTimespan Span = FTimespan::FromHours(1.0);
	FTimespan Other = FTimespan::FromMinutes(30.0);
	Span += Other;
	return Span.GetTotalMinutes() == 90.0 && Other.GetTotalMinutes() == 30.0;
}
/** @end */

/**
 * @begin subtract-assign
 * @summary Compound assignment mutates Span only.
 */
bool ObserveSubtractAssignNominal()
{
	FTimespan Span = FTimespan::FromHours(1.0);
	FTimespan Other = FTimespan::FromMinutes(30.0);
	FTimespan Difference = Span - Other;
	Span -= Other;
	return Difference.GetTotalMinutes() == 30.0 && Span.GetTotalMinutes() == 30.0;
}
/** @end */

/**
 * @begin multiply-assign
 * @summary Compound assignment mutates Span only.
 */
bool ObserveMultiplyAssignNominal()
{
	FTimespan Span = FTimespan::FromHours(1.0);
	FTimespan Scaled = Span * 2.0;
	Span *= 2.0;
	return Scaled.GetTotalHours() == 2.0 && Span.GetTotalHours() == 2.0;
}
/** @end */

/**
 * @begin divide-assign
 * @summary Compound assignment mutates Span only.
 */
bool ObserveDivideAssignNominal()
{
	FTimespan Span = FTimespan::FromHours(2.0);
	FTimespan Divided = Span / 2.0;
	Span /= 2.0;
	FTimespan Ninety = FTimespan::FromMinutes(90.0);
	FTimespan Remainder = Ninety % FTimespan::FromHours(1.0);
	return Divided.GetTotalHours() == 1.0 && Span.GetTotalHours() == 1.0 && Remainder.GetTotalMinutes() == 30.0;
}
/** @end */

/**
 * @begin mutates-span-only
 * @summary Mutates Span only.
 */
bool ObserveSurface015Nominal()
{
	FTimespan Span = FTimespan::FromMinutes(90.0);
	FTimespan Other = FTimespan::FromHours(1.0);
	FTimespan OriginalOther = Other;
	Span %= Other;
	bool bRemainderIsThirty = Span.GetTotalMinutes() == 30.0;
	Span %= FTimespan::FromMinutes(30.0);
	return bRemainderIsThirty && Other == OriginalOther && Span.IsZero();
}
/** @end */

/**
 * @begin from-days
 * @summary Observe FTimespan from days behavior.
 */
// Expected
// observations: FromHours(1) has 1 total hour. FromDays(0) is zero.
// Default ToString is non-empty. Pattern ToString is non-empty.
// Boundary/ownership: Factories return new durations. Format is a UE timespan
// pattern, not printf.
bool ObserveFromDaysNominal()
{
	FTimespan Span = FTimespan::FromDays(1.0);
	FTimespan Zero = FTimespan::FromDays(0.0);
	return Span.GetTotalDays() == 1.0 && Zero.IsZero();
}
/** @end */

/**
 * @begin from-hours
 * @summary pattern, not printf.
 */
// Expected

bool ObserveFromHoursNominal()
{
	FTimespan Span = FTimespan::FromHours(2.0);
	return Span.GetTotalHours() == 2.0;
}
/** @end */

/**
 * @begin from-microseconds
 * @summary pattern, not printf.
 */
// Expected

bool ObserveFromMicrosecondsNominal()
{
	FTimespan Span = FTimespan::FromMicroseconds(1000.0);
	return Span.GetTotalMilliseconds() == 1.0;
}
/** @end */

/**
 * @begin from-milliseconds
 * @summary pattern, not printf.
 */
// Expected

bool ObserveFromMillisecondsNominal()
{
	FTimespan Span = FTimespan::FromMilliseconds(1000.0);
	return Span.GetTotalSeconds() == 1.0;
}
/** @end */

/**
 * @begin from-minutes
 * @summary pattern, not printf.
 */
// Expected

bool ObserveFromMinutesNominal()
{
	FTimespan Span = FTimespan::FromMinutes(90.0);
	return Span.GetTotalHours() == 1.5;
}
/** @end */

/**
 * @begin from-seconds
 * @summary pattern, not printf.
 */
// Expected

bool ObserveFromSecondsNominal()
{
	FTimespan Span = FTimespan::FromSeconds(60.0);
	return Span.GetTotalMinutes() == 1.0;
}
/** @end */

/**
 * @begin to-string
 * @summary pattern, not printf.
 */
// Expected

bool ObserveToStringNominal()
{
	FTimespan Span = FTimespan::FromHours(1.0);
	FString DefaultText = Span.ToString();
	FString PatternText = Span.ToString("%h:%m:%s");
	FString ZeroText = FTimespan::Zero().ToString();
	return DefaultText.Len() > 0 && PatternText.Len() > 0 && ZeroText.Len() > 0;
}
/** @end */

/**
 * @begin zero
 * @summary a diagnostic boundary and is not invoked in the nominal path.
 */
bool ObserveZeroNominal()
{
	FTimespan Zero = FTimespan::Zero();
	return Zero.IsZero() && Zero.GetTicks() == 0;
}
/** @end */

/**
 * @begin ratio
 * @summary a diagnostic boundary and is not invoked in the nominal path.
 */
bool ObserveRatioNominal()
{
	float64 Two = FTimespan::Ratio(FTimespan::FromHours(2.0), FTimespan::FromHours(1.0));
	float64 One = FTimespan::Ratio(FTimespan::FromMinutes(30.0), FTimespan::FromMinutes(30.0));
	return Two == 2.0 && One == 1.0;
}
/** @end */

/**
 * @begin FTimespan-Operators_01-ordering
 * @summary Boundary/ownership: Equality is by tick count.
 * @topic Deferred
 */
bool ObserveOrderingNominal()
{
	FTimespan OneHour = FTimespan::FromHours(1.0);
	FTimespan TwoHours = FTimespan::FromHours(2.0);
	return (OneHour <= TwoHours) && (OneHour <= FTimespan::FromHours(1.0)) && !(TwoHours <= OneHour) && (TwoHours >= OneHour);
}
/** @end */

/**
 * @begin equality
 * @summary Boundary/ownership: Equality is by tick count.
 */
bool ObserveEqualityNominal()
{
	FTimespan Left = FTimespan::FromHours(1.0);
	FTimespan Right = FTimespan::FromMinutes(60.0);
	FTimespan Zero = FTimespan::Zero();
	return (Left == Right) && (Zero == FTimespan::Zero()) && !(Left == Zero);
}
/** @end */

/**
 * @begin get-days
 * @summary getters do not mutate the receiver.
 */
bool ObserveGetDaysNominal()
{
	FTimespan Span = FTimespan::FromDays(2.0);
	FTimespan Zero = FTimespan::Zero();
	return Span.GetDays() == 2 && Zero.GetDays() == 0;
}
/** @end */

/**
 * @begin get-duration
 * @summary getters do not mutate the receiver.
 */
bool ObserveGetDurationNominal()
{
	FTimespan Negative = -FTimespan::FromHours(1.0);
	FTimespan Absolute = Negative.GetDuration();
	return Absolute.GetTotalHours() == 1.0 && Negative.GetTotalHours() == -1.0;
}
/** @end */

/**
 * @begin get-fraction-micro
 * @summary getters do not mutate the receiver.
 */
bool ObserveGetFractionMicroNominal()
{
	FTimespan Span = FTimespan::FromMicroseconds(250.0);
	return Span.GetFractionMicro() == 250;
}
/** @end */

/**
 * @begin get-fraction-milli
 * @summary getters do not mutate the receiver.
 */
bool ObserveGetFractionMilliNominal()
{
	FTimespan Span = FTimespan::FromMilliseconds(5.0);
	return Span.GetFractionMilli() == 5;
}
/** @end */

/**
 * @begin get-fraction-nano
 * @summary getters do not mutate the receiver.
 */
bool ObserveGetFractionNanoNominal()
{
	FTimespan Span = FTimespan(0, 0, 0, 0, 100);
	return Span.GetFractionNano() == 100;
}
/** @end */

/**
 * @begin get-fraction-ticks
 * @summary getters do not mutate the receiver.
 */
bool ObserveGetFractionTicksNominal()
{
	FTimespan Span = FTimespan::FromMilliseconds(1.0);
	return Span.GetFractionTicks() == 10000;
}
/** @end */

/**
 * @begin get-hours
 * @summary getters do not mutate the receiver.
 */
bool ObserveGetHoursNominal()
{
	FTimespan Span = FTimespan(2, 3, 0);
	return Span.GetHours() == 2;
}
/** @end */

/**
 * @begin get-minutes
 * @summary getters do not mutate the receiver.
 */
bool ObserveGetMinutesNominal()
{
	FTimespan Span = FTimespan(2, 3, 4);
	return Span.GetMinutes() == 3;
}
/** @end */

/**
 * @begin get-seconds
 * @summary getters do not mutate the receiver.
 */
bool ObserveGetSecondsNominal()
{
	FTimespan Span = FTimespan(2, 3, 4);
	return Span.GetSeconds() == 4;
}
/** @end */

/**
 * @begin get-ticks
 * @summary getters do not mutate the receiver.
 */
bool ObserveGetTicksNominal()
{
	FTimespan Span = FTimespan::FromSeconds(1.0);
	FTimespan Zero = FTimespan::Zero();
	return Span.GetTicks() > 0 && Zero.GetTicks() == 0;
}
/** @end */

/**
 * @begin get-total-days
 * @summary not an empty optional.
 */
bool ObserveGetTotalDaysNominal()
{
	FTimespan Span = FTimespan::FromHours(24.0);
	return Span.GetTotalDays() == 1.0;
}
/** @end */

/**
 * @begin get-total-hours
 * @summary not an empty optional.
 */
bool ObserveGetTotalHoursNominal()
{
	FTimespan Span = FTimespan::FromMinutes(90.0);
	return Span.GetTotalHours() == 1.5;
}
/** @end */

/**
 * @begin get-total-microseconds
 * @summary not an empty optional.
 */
bool ObserveGetTotalMicrosecondsNominal()
{
	FTimespan Span = FTimespan::FromMilliseconds(1.0);
	return Span.GetTotalMicroseconds() == 1000.0;
}
/** @end */

/**
 * @begin get-total-milliseconds
 * @summary not an empty optional.
 */
bool ObserveGetTotalMillisecondsNominal()
{
	FTimespan Span = FTimespan::FromSeconds(1.0);
	return Span.GetTotalMilliseconds() == 1000.0;
}
/** @end */

/**
 * @begin get-total-minutes
 * @summary not an empty optional.
 */
bool ObserveGetTotalMinutesNominal()
{
	FTimespan Span = FTimespan::FromHours(1.0);
	return Span.GetTotalMinutes() == 60.0;
}
/** @end */

/**
 * @begin get-total-seconds
 * @summary not an empty optional.
 */
bool ObserveGetTotalSecondsNominal()
{
	FTimespan Span = FTimespan::FromMinutes(1.0);
	return Span.GetTotalSeconds() == 60.0;
}
/** @end */

/**
 * @begin is-zero
 * @summary not an empty optional.
 */
bool ObserveIsZeroNominal()
{
	return FTimespan::Zero().IsZero() && !FTimespan::FromHours(1.0).IsZero();
}
/** @end */

/**
 * @begin max-value
 * @summary not an empty optional.
 * @topic Deferred
 */
bool ObserveMaxValueNominal()
{
	FTimespan MaxValue = FTimespan::MaxValue();
	return MaxValue > FTimespan::Zero();
}
/** @end */

/**
 * @begin min-value
 * @summary not an empty optional.
 * @topic Deferred
 */
bool ObserveMinValueNominal()
{
	FTimespan MinValue = FTimespan::MinValue();
	return MinValue < FTimespan::Zero();
}
/** @end */
