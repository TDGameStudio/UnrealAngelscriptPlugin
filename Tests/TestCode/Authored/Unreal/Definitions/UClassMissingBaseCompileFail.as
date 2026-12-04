/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UClassMissingBaseCompileFail.
 * @topic Unreal
 * @topic Definitions
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UClassMissingBaseCompileFail.
 * @topic Unreal
 */
class UUD_90_UClassMissingBas_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_290)
	int32 BadProp = 290;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UClassMissingBaseCompileFail.
 * @topic Unreal
 */
class AUD_90_UClassMissingBas_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_290)
	void BadFunc() {}
}
/** @end */
