/**
 * @version v1
 * @summary An & TArray<UObject> replaces every handle in place by range-for ref.
 * @topic Containers
 *
 * MutateForEachElementUObject
 */
/**
 * @begin MutateForEachElementUObject
 * @summary An & TArray<UObject> replaces every handle in place by range-for ref.
 * @topic Containers
 */
UCLASS()
class UTArrayMutateForEachElementUObjectHost : UObject
{
}

void MutateForEachElementUObject(TArray<UObject>& Values)
{
	UObject Replacement = NewObject(GetTransientPackage(), UTArrayMutateForEachElementUObjectHost::StaticClass(), FName("MutateForEachElement_R"), true);
	for (UObject& Value : Values)
	{
		Value = Replacement;
	}
}
/** @end */
