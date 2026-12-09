/**
 * @summary Retired external declaration modifier is rejected at compile time.
 * @topic Language, Syntax, CoreHost, CompileFail
 */

/**
 * @begin ExternalDeclCompileFail
 * @summary Retired external declaration modifier is rejected at compile time.
 */
external class FRetiredExternal
{
	int32 Value = 2;
}
/** @end */

/**
 * @begin ExternalDeclCompileFail_variant
 * @summary Variant check: Retired external declaration modifier is rejected at compile time.
 */
// Variant for ExternalDeclCompileFail
external class FRetiredExternal
{
	int32 Value = 2;
}
/** @end */
