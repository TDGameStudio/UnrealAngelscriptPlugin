/**
 * @version v1
 * @summary UE-AS frontend feature coverage for MixinExtensionCompileFailNoReceiver.
 * @topic Unreal
 * @topic Features
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for MixinExtensionCompileFailNoReceiver.
 * @topic Unreal
 */
class UUF_107_MixinExtensionCo_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_107)
	int32 BadProp = 107;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for MixinExtensionCompileFailNoReceiver.
 * @topic Unreal
 */
class AUF_107_MixinExtensionCo_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_107)
	void BadFunc() {}
}
/** @end */
