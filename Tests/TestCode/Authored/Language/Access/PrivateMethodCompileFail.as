/**
 * @summary Subclass invoking a private base method is rejected at compile time.
 * @topic Language, Access, CoreTest, CompileFail
 */

/**
 * @begin PrivateMethodCompileFail
 * @summary Subclass invoking a private base method is rejected at compile time.
 */
class FPrivateBase
{
	private int32 Hidden() const { return 3; }
}
class FPrivateChild : FPrivateBase
{
	int32 TryCall() const { return Hidden(); }
}
/** @end */

/**
 * @begin PrivateMethodCompileFail_variant
 * @summary Variant check: Subclass invoking a private base method is rejected at compile time.
 */
// Variant for PrivateMethodCompileFail
class FPrivateBase
{
	private int32 Hidden() const { return 3; }
}
class FPrivateChild : FPrivateBase
{
	int32 TryCall() const { return Hidden(); }
}
/** @end */
