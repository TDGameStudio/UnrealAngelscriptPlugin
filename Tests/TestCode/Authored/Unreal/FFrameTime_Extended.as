/**
 * @version v1
 * @summary Extended FFrameTime host API coverage.
 * @topic Unreal
 * @topic FFrameTime
 */
/**
 * @begin frame-time-floor-ceil-round
 * @summary Verify FFrameTime FloorToFrame, CeilToFrame, and RoundToFrame.
 * @topic Unreal
 */
bool TestFrameTimeRounding()
{
	FFrameTime T(FFrameNumber(10), 0.75f);
	return T.FloorToFrame().Value == 10 && T.CeilToFrame().Value == 11 && T.RoundToFrame().Value == 11;
}
/** @end */
/**
 * @begin frame-time-decimal
 * @summary Verify FFrameTime AsDecimal and FromDecimal conversions.
 * @topic Unreal
 */
bool TestFrameTimeDecimal()
{
	FFrameTime T = FFrameTime::FromDecimal(12.5);
	return T.FloorToFrame().Value == 12 && FMath::IsNearlyEqual(T.AsDecimal(), 12.5);
}
/** @end */
/**
 * @begin frame-time-rate-conversion
 * @summary Verify FFrameRate AsSeconds and AsInterval calculations.
 * @topic Unreal
 */
bool TestFrameRateSeconds()
{
	FFrameRate Rate(60, 1);
	float64 Sec = Rate.AsSeconds(FFrameTime(FFrameNumber(120)));
	return FMath::IsNearlyEqual(Sec, 2.0);
}
/** @end */
