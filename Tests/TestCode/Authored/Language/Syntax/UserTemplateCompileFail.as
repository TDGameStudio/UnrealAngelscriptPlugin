/**
 * @summary User-defined script template declarations are rejected at compile time.
 * @topic Language, Syntax, CoreTest, CompileFail
 */

/**
 * @begin UserTemplateCompileFail
 * @summary User-defined script template declarations are rejected at compile time.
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
 */
// Variant for UserTemplateCompileFail
template<typename T>
class FUserTemplate
{
	T Item;
}
/** @end */
