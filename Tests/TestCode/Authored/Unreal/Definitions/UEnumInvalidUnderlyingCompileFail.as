/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumInvalidUnderlyingCompileFail.
 * @topic Unreal
 * @topic Definitions
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UEnumInvalidUnderlyingCompileFail.
 * @topic Unreal
 */
class UUD_55_UEnumInvalidUnde_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_255)
	int32 BadProp = 255;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UEnumInvalidUnderlyingCompileFail.
 * @topic Unreal
 */
class AUD_55_UEnumInvalidUnde_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_255)
	void BadFunc() {}
}
/** @end */
