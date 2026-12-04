/**
 * @version v1
 * @summary Subclass invoking a private base method is rejected at compile time.
 * @topic Language
 * @topic Access
 * @topic CompileFail
 *
 * PrivateMethodCompileFail // Subclass invoking a private base method is rejected at compile time.
 * PrivateMethodCompileFail_variant // Variant check: Subclass invoking a private base method is rejected at compile time.
 */
/**
 * @begin PrivateMethodCompileFail
 * @summary Subclass invoking a private base method is rejected at compile time.
 * @topic Language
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
 * @topic Language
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
