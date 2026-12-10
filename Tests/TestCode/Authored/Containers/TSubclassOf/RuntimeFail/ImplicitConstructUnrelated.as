/**
 * @summary Implicit construct from an unrelated class throws Class set to TSubclassOf<> was not a child of templated class.
 * @topic Containers, TSubclassOf, GameTest, RuntimeFail
 */

/**
 * @begin ImplicitConstructUnrelated
 * @summary Implicit construct from an unrelated class throws Class set to TSubclassOf<> was not a child of templated class.
 */
UCLASS()
class UImplicitUnrelatedBase : UObject
{
}

UCLASS()
class UImplicitUnrelatedOther : UObject
{
}

void ImplicitConstructUnrelated()
{
	TSubclassOf<AActor> Class = UImplicitUnrelatedOther::StaticClass();
}
/** @end */
