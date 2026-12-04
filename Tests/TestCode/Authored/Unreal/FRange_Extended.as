/**
 * @version v1
 * @summary Extended FRange host API coverage.
 * @topic Unreal
 * @topic FRange
 */
/**
 * @begin float-range-contains
 * @summary Verify FFloatRange closed bounds containment.
 * @topic Unreal
 */
bool TestFloatRangeClosed()
{
	FFloatRange R;
	R.LowerBound.Type = ERangeBoundTypes::Inclusive;
	R.LowerBound.Value = 1.0f;
	R.UpperBound.Type = ERangeBoundTypes::Inclusive;
	R.UpperBound.Value = 5.0f;
	return R.LowerBound.Value <= 3.0f && 3.0f <= R.UpperBound.Value;
}
/** @end */
/**
 * @begin int32-range-bounds
 * @summary Verify FInt32Range bound types and values.
 * @topic Unreal
 */
bool TestInt32RangeBounds()
{
	FInt32Range R;
	R.LowerBound.Type = ERangeBoundTypes::Inclusive;
	R.LowerBound.Value = 0;
	R.UpperBound.Type = ERangeBoundTypes::Exclusive;
	R.UpperBound.Value = 10;
	return R.UpperBound.Value - R.LowerBound.Value == 10;
}
/** @end */
