/**
 * @version v1
 * @summary An & TMap<int, UObject> Adds one handle after visiting existing pairs.
 * @topic Containers
 *
 * MutateForEachPairUObject
 */
/**
 * @begin MutateForEachPairUObject
 * @summary An & TMap<int, UObject> Adds one handle after visiting existing pairs.
 * @topic Containers
 */
UCLASS()
class UTMapMutateForEachPairUObjectHost : UObject
{
}

void MutateForEachPairUObject(TMap<int, UObject>& Values)
{
	int Count = 0;
	for (auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		UObject Value = __Pair.Value;
		if (Value != nullptr)
		{
			Count += 1;
		}
	}
	Values.Add(30, NewObject(GetTransientPackage(), UTMapMutateForEachPairUObjectHost::StaticClass(), FName("ForEach_Mutate"), true));
}
/** @end */
