/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultCdoInvalidFieldCompileFail.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for DefaultCdoInvalidFieldCompileFail.
 * @topic Unreal
 */
class UUF_92_DefaultCdoInvali_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_92)
	int32 BadProp = 92;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for DefaultCdoInvalidFieldCompileFail.
 * @topic Unreal
 */
class AUF_92_DefaultCdoInvali_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_92)
	void BadFunc() {}
}
/** @end */
