/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassAbstractCompileFail.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UClassAbstractCompileFail.
 * @topic Unreal
 */
class UUF_16_UClassAbstractCo_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_16)
	int32 BadProp = 16;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UClassAbstractCompileFail.
 * @topic Unreal
 */
class AUF_16_UClassAbstractCo_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_16)
	void BadFunc() {}
}
/** @end */
