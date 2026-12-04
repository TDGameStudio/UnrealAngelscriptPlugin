/**
 * @version v1
 * @summary Composition coverage for ContainerCompositionInvalidKeyCompileFail.
 * @topic Containers
 * @topic Composition
 * @topic CompileFail
 */
/**
 * @begin reject-primary
 * @summary Primary compile-fail check for ContainerCompositionInvalidKeyCompileFail.
 * @topic Containers
 */
class UW3_325_ContainerCompo_BadA : UObject
{
	UPROPERTY(InvalidSpecifier_825)
	int32 BadProp = 825;
}
/** @end */
/**
 * @begin reject-secondary
 * @summary Secondary compile-fail check for ContainerCompositionInvalidKeyCompileFail.
 * @topic Containers
 */
class AW3_325_ContainerCompo_BadB : AActor
{
	UFUNCTION(InvalidFuncFlag_825)
	void BadFunc() {}
}
/** @end */
