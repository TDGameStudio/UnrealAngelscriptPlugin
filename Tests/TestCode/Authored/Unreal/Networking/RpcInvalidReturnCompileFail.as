/**
 * @version v1
 * @summary Networking coverage for RpcInvalidReturnCompileFail.
 * @topic Unreal
 * @topic Networking
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for RpcInvalidReturnCompileFail.
 * @topic Unreal
 */
class UW3_115_RpcInvalidRetu_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_615)
	int32 BadProp = 615;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for RpcInvalidReturnCompileFail.
 * @topic Unreal
 */
class AW3_115_RpcInvalidRetu_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_615)
	void BadFunc() {}
}
/** @end */
