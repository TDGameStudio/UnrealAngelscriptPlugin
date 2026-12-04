/**
 * @version v1
 * @summary UI coverage for UUserWidgetInvalidBindCompileFail.
 * @topic Unreal
 * @topic UI
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UUserWidgetInvalidBindCompileFail.
 * @topic Unreal
 */
class UW3_70_UUserWidgetInv_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_570)
	int32 BadProp = 570;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UUserWidgetInvalidBindCompileFail.
 * @topic Unreal
 */
class AW3_70_UUserWidgetInv_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_570)
	void BadFunc() {}
}
/** @end */
