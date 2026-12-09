/**
 * @summary opAssign of an unrelated class throws Class set to TSubclassOf<> was not a child of templated class.
 * @topic Containers, TSubclassOf, GameHost, RuntimeFail
 */

/**
 * @begin AssignUnrelatedViaOpAssign
 * @summary opAssign of an unrelated class throws Class set to TSubclassOf<> was not a child of templated class.
 */
UCLASS()
class UAssignUnrelatedBase : UObject
{
}

UCLASS()
class UAssignUnrelatedOther : UObject
{
}

void AssignUnrelatedViaOpAssign()
{
	TSubclassOf<AActor> Class;
	Class = UAssignUnrelatedOther::StaticClass();
}
/** @end */
