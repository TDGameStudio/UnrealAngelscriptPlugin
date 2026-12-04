/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UClassFinalNoSubclassCompileFail.
 * @topic Unreal
 * @topic Definitions
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UClassFinalNoSubclassCompileFail.
 * @topic Unreal
 */
class UUD_88_UClassFinalNoSub_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_288)
	int32 BadProp = 288;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UClassFinalNoSubclassCompileFail.
 * @topic Unreal
 */
class AUD_88_UClassFinalNoSub_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_288)
	void BadFunc() {}
}
/** @end */
