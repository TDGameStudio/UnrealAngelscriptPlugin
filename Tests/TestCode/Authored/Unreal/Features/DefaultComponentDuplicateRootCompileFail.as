/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultComponentDuplicateRootCompileFail.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for DefaultComponentDuplicateRootCompileFail.
 * @topic Unreal
 */
class UUF_73_DefaultComponent_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_73)
	int32 BadProp = 73;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for DefaultComponentDuplicateRootCompileFail.
 * @topic Unreal
 */
class AUF_73_DefaultComponent_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_73)
	void BadFunc() {}
}
/** @end */
