/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultComponentNonSceneRootCompileFail.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for DefaultComponentNonSceneRootCompileFail.
 * @topic Unreal
 */
class UUF_78_DefaultComponent_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_78)
	int32 BadProp = 78;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for DefaultComponentNonSceneRootCompileFail.
 * @topic Unreal
 */
class AUF_78_DefaultComponent_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_78)
	void BadFunc() {}
}
/** @end */
