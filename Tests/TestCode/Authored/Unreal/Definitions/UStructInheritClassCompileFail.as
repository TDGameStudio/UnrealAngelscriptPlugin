/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructInheritClassCompileFail.
 * @topic Unreal
 * @topic Definitions
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UStructInheritClassCompileFail.
 * @topic Unreal
 */
class UUD_35_UStructInheritCl_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_235)
	int32 BadProp = 235;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UStructInheritClassCompileFail.
 * @topic Unreal
 */
class AUD_35_UStructInheritCl_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_235)
	void BadFunc() {}
}
/** @end */
