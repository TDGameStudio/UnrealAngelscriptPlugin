/**
 * @summary Explicit numeric cast forms without observation wrappers.
 * @topic Language, Casting, JIT
 */

/**
 * @begin explicit-float-to-int
 * @summary Authored language form for explicit float to int.
 * @topic CoreTest
 */
int ExplicitFloatToInt()
{
	return int(3.9f);
}
/** @end */

/**
 * @begin explicit-int-to-float
 * @summary Authored language form for explicit int to float.
 * @topic CoreTest
 */
float ExplicitIntToFloat()
{
	return float(3);
}
/** @end */

/**
 * @begin explicit-int-to-uint8
 * @summary Authored language form for explicit int to uint8.
 * @topic CoreTest
 */
uint8 ExplicitIntToUint8()
{
	return uint8(200);
}
/** @end */

/**
 * @begin explicit-float-to-uint8
 * @summary Authored language form for explicit float to uint8.
 * @topic RuntimeTest, Deferred
 */
uint8 ExplicitFloatToUint8()
{
	return uint8(3.9f);
}
/** @end */

/**
 * @begin explicit-int64-to-int
 * @summary Authored language form for explicit int64 to int.
 * @topic CoreTest
 */
int ExplicitInt64ToInt()
{
	int64 Wide = 7;
	return int(Wide);
}
/** @end */

/**
 * @begin explicit-bool-to-int
 * @summary Authored language form for explicit bool to int.
 * @topic RuntimeTest, Deferred
 */
int ExplicitBoolToInt()
{
	return int(true);
}
/** @end */
