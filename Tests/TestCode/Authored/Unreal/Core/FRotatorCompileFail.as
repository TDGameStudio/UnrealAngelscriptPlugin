/**
 * @summary FRotator instantiations that must not compile.
 * @topic Unreal, CoreStructs, GameTest, CompileFail
 */

/**
 * @begin lerp-unsupported
 * @summary FRotator::Lerp is not bound, so this program is rejected.
 */
// The isolated failing program: the static Lerp helper has no script-facing signature.
FRotator TryLerp()
{
	FRotator A = FRotator(0, 0, 0);
	FRotator B = FRotator(90, 90, 90);
	return FRotator::Lerp(A, B, 0.5);
}
/** @end */

/**
 * @begin unary-negate-unsupported
 * @summary Unary negate is not bound on FRotator, so this program is rejected.
 */
// The isolated failing program: unary negate has no script-facing signature on FRotator.
FRotator TryNegate()
{
	FRotator Rotator = FRotator(10, 20, 30);
	return -Rotator;
}
/** @end */
