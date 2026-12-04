/**
 * @version v1
 * @summary Retired external declaration modifier is rejected at compile time.
 * @topic Language
 * @topic Syntax
 * @topic CompileFail
 *
 * ExternalDeclCompileFail // Retired external declaration modifier is rejected at compile time.
 * ExternalDeclCompileFail_variant // Variant check: Retired external declaration modifier is rejected at compile time.
 */
/**
 * @begin ExternalDeclCompileFail
 * @summary Retired external declaration modifier is rejected at compile time.
 * @topic Language
 */
external class FRetiredExternal
{
	int32 Value = 2;
}
/** @end */
/**
 * @begin ExternalDeclCompileFail_variant
 * @summary Variant check: Retired external declaration modifier is rejected at compile time.
 * @topic Language
 */
// Variant for ExternalDeclCompileFail
external class FRetiredExternal
{
	int32 Value = 2;
}
/** @end */
