/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumNegativeValueRejectCompileFail.
 * @topic Unreal
 * @topic Definitions
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UEnumNegativeValueRejectCompileFail.
 * @topic Unreal
 */
class UUD_48_UEnumNegativeVal_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_248)
	int32 BadProp = 248;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UEnumNegativeValueRejectCompileFail.
 * @topic Unreal
 */
class AUD_48_UEnumNegativeVal_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_248)
	void BadFunc() {}
}
/** @end */
