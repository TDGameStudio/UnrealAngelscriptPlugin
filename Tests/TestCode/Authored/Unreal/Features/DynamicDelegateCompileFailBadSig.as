/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DynamicDelegateCompileFailBadSig.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for DynamicDelegateCompileFailBadSig.
 * @topic Unreal
 */
class UUF_101_DynamicDelegateC_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_101)
	int32 BadProp = 101;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for DynamicDelegateCompileFailBadSig.
 * @topic Unreal
 */
class AUF_101_DynamicDelegateC_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_101)
	void BadFunc() {}
}
/** @end */
