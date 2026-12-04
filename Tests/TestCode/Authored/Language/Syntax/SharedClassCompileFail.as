/**
 * @version v1
 * @summary Retired shared class modifier is rejected at compile time.
 * @topic Language
 * @topic Syntax
 * @topic CompileFail
 *
 * SharedClassCompileFail // Retired shared class modifier is rejected at compile time.
 * SharedClassCompileFail_variant // Variant check: Retired shared class modifier is rejected at compile time.
 */
/**
 * @begin SharedClassCompileFail
 * @summary Retired shared class modifier is rejected at compile time.
 * @topic Language
 */
shared class FRetiredShared
{
	int32 Value = 1;
}
/** @end */
/**
 * @begin SharedClassCompileFail_variant
 * @summary Variant check: Retired shared class modifier is rejected at compile time.
 * @topic Language
 */
// Variant for SharedClassCompileFail
shared class FRetiredShared
{
	int32 Value = 1;
}
/** @end */
