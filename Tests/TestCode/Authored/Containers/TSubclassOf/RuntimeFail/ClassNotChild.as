/**
 * @summary Set of an unrelated class throws Class set to TSubclassOf<> was not a child of templated class.
 * @topic Containers, TSubclassOf, GameTest, RuntimeFail
 */

/**
 * @begin ClassNotChild
 * @summary Set of an unrelated class throws Class set to TSubclassOf<> was not a child of templated class.
 */
UCLASS()
class UClassNotChildBase : UObject
{
}

UCLASS()
class UClassNotChildUnrelated : UObject
{
}

void ClassNotChild()
{
	TSubclassOf<AActor> Class;
	Class = UClassNotChildUnrelated::StaticClass();
}
/** @end */
