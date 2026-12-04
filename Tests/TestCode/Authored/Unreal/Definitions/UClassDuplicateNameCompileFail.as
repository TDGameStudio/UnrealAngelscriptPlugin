/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UClassDuplicateNameCompileFail.
 * @topic Unreal
 * @topic Definitions
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UClassDuplicateNameCompileFail.
 * @topic Unreal
 */
class UUD_89_UClassDuplicateN_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_289)
	int32 BadProp = 289;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UClassDuplicateNameCompileFail.
 * @topic Unreal
 */
class AUD_89_UClassDuplicateN_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_289)
	void BadFunc() {}
}
/** @end */
