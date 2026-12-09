/**
 * @summary Retired virtual property get/set block syntax is rejected at compile time.
 * @topic Language, Syntax, CoreHost, CompileFail
 */

/**
 * @begin VirtualPropertyBlockCompileFail
 * @summary Retired virtual property get/set block syntax is rejected at compile time.
 */
class FVPropHost
{
	int32 Count { get const { return 1; } set { } }
}
/** @end */

/**
 * @begin VirtualPropertyBlockCompileFail_variant
 * @summary Variant check: Retired virtual property get/set block syntax is rejected at compile time.
 */
// Variant for VirtualPropertyBlockCompileFail
class FVPropHost
{
	int32 Count { get const { return 1; } set { } }
}
/** @end */
