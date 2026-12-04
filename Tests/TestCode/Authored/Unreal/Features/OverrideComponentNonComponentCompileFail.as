/**
 * @version v1
 * @summary UE-AS frontend feature coverage for OverrideComponentNonComponentCompileFail.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for OverrideComponentNonComponentCompileFail.
 * @topic Unreal
 */
class UUF_77_OverrideComponen_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_77)
	int32 BadProp = 77;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for OverrideComponentNonComponentCompileFail.
 * @topic Unreal
 */
class AUF_77_OverrideComponen_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_77)
	void BadFunc() {}
}
/** @end */
