/**
 * @version v1
 * @summary Retired virtual property get/set block syntax is rejected at compile time.
 * @topic Language
 * @topic Syntax
 * @topic CompileFail
 *
 * VirtualPropertyBlockCompileFail // Retired virtual property get/set block syntax is rejected at compile time.
 * VirtualPropertyBlockCompileFail_variant // Variant check: Retired virtual property get/set block syntax is rejected at compile time.
 */
/**
 * @begin VirtualPropertyBlockCompileFail
 * @summary Retired virtual property get/set block syntax is rejected at compile time.
 * @topic Language
 */
class FVPropHost
{
	int32 Count { get const { return 1; } set { } }
}
/** @end */
/**
 * @begin VirtualPropertyBlockCompileFail_variant
 * @summary Variant check: Retired virtual property get/set block syntax is rejected at compile time.
 * @topic Language
 */
// Variant for VirtualPropertyBlockCompileFail
class FVPropHost
{
	int32 Count { get const { return 1; } set { } }
}
/** @end */
