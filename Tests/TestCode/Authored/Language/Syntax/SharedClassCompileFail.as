/**
 * @summary Retired shared class modifier is rejected at compile time.
 * @topic Language, Syntax, CoreTest, CompileFail
 */

/**
 * @begin SharedClassCompileFail
 * @summary Retired shared class modifier is rejected at compile time.
 */
shared class FRetiredShared
{
	int32 Value = 1;
}
/** @end */

/**
 * @begin SharedClassCompileFail_variant
 * @summary Variant check: Retired shared class modifier is rejected at compile time.
 */
// Variant for SharedClassCompileFail
shared class FRetiredShared
{
	int32 Value = 1;
}
/** @end */
