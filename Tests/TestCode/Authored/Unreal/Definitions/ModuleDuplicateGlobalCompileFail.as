/**
 * @version v1
 * @summary UE-AS reflection definition coverage for ModuleDuplicateGlobalCompileFail.
 * @topic Unreal
 * @topic Definitions
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for ModuleDuplicateGlobalCompileFail.
 * @topic Unreal
 */
class UUD_110_ModuleDuplicateG_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_310)
	int32 BadProp = 310;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for ModuleDuplicateGlobalCompileFail.
 * @topic Unreal
 */
class AUD_110_ModuleDuplicateG_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_310)
	void BadFunc() {}
}
/** @end */
