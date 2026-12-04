/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructCircularValueCompileFail.
 * @topic Unreal
 * @topic Definitions
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UStructCircularValueCompileFail.
 * @topic Unreal
 */
class UUD_34_UStructCircularV_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_234)
	int32 BadProp = 234;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UStructCircularValueCompileFail.
 * @topic Unreal
 */
class AUD_34_UStructCircularV_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_234)
	void BadFunc() {}
}
/** @end */
