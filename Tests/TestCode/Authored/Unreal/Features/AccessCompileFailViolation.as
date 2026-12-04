/**
 * @version v1
 * @summary UE-AS frontend feature coverage for AccessCompileFailViolation.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for AccessCompileFailViolation.
 * @topic Unreal
 */
class UUF_85_AccessCompileFai_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_85)
	int32 BadProp = 85;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for AccessCompileFailViolation.
 * @topic Unreal
 */
class AUF_85_AccessCompileFai_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_85)
	void BadFunc() {}
}
/** @end */
