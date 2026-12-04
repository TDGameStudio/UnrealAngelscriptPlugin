/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UFunctionInvalidSpecCompileFail.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for UFunctionInvalidSpecCompileFail.
 * @topic Unreal
 */
class UUF_60_UFunctionInvalid_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_60)
	int32 BadProp = 60;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for UFunctionInvalidSpecCompileFail.
 * @topic Unreal
 */
class AUF_60_UFunctionInvalid_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_60)
	void BadFunc() {}
}
/** @end */
