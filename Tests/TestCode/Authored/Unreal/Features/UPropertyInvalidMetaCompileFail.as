/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyInvalidMetaCompileFail.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UPropertyInvalidMetaCompileFail.
 * @topic Unreal
 */
class UUF_40_UPropertyInvalid_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_40)
	int32 BadProp = 40;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UPropertyInvalidMetaCompileFail.
 * @topic Unreal
 */
class AUF_40_UPropertyInvalid_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_40)
	void BadFunc() {}
}
/** @end */
