/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultComponentAttachMissingCompileFail.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for DefaultComponentAttachMissingCompileFail.
 * @topic Unreal
 */
class UUF_74_DefaultComponent_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_74)
	int32 BadProp = 74;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for DefaultComponentAttachMissingCompileFail.
 * @topic Unreal
 */
class AUF_74_DefaultComponent_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_74)
	void BadFunc() {}
}
/** @end */
