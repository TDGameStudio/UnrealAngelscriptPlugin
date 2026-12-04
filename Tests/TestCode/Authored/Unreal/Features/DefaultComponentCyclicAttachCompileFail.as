/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultComponentCyclicAttachCompileFail.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for DefaultComponentCyclicAttachCompileFail.
 * @topic Unreal
 */
class UUF_75_DefaultComponent_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_75)
	int32 BadProp = 75;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for DefaultComponentCyclicAttachCompileFail.
 * @topic Unreal
 */
class AUF_75_DefaultComponent_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_75)
	void BadFunc() {}
}
/** @end */
