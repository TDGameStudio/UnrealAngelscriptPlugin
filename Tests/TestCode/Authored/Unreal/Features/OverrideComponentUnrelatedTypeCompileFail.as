/**
 * @version v1
 * @summary UE-AS frontend feature coverage for OverrideComponentUnrelatedTypeCompileFail.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for OverrideComponentUnrelatedTypeCompileFail.
 * @topic Unreal
 */
class UUF_76_OverrideComponen_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_76)
	int32 BadProp = 76;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for OverrideComponentUnrelatedTypeCompileFail.
 * @topic Unreal
 */
class AUF_76_OverrideComponen_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_76)
	void BadFunc() {}
}
/** @end */
