/**
 * @version v1
 * @summary User-defined script template declarations are rejected at compile time.
 * @topic Language
 * @topic Syntax
 * @topic CompileFail
 *
 * UserTemplateCompileFail // User-defined script template declarations are rejected at compile time.
 * UserTemplateCompileFail_variant // Variant check: User-defined script template declarations are rejected at compile time.
 */
/**
 * @begin UserTemplateCompileFail
 * @summary User-defined script template declarations are rejected at compile time.
 * @topic Language
 */
template<typename T>
class FUserTemplate
{
	T Item;
}
/** @end */
/**
 * @begin UserTemplateCompileFail_variant
 * @summary Variant check: User-defined script template declarations are rejected at compile time.
 * @topic Language
 */
// Variant for UserTemplateCompileFail
template<typename T>
class FUserTemplate
{
	T Item;
}
/** @end */
