/**
 * @version v1
 * @summary An & TMap<int, UObject> is filled by range-for from a local source.
 * @topic Containers
 *
 * FillByForEachPairUObject
 */
/**
 * @begin FillByForEachPairUObject
 * @summary An & TMap<int, UObject> is filled by range-for from a local source.
 * @topic Containers
 */
UCLASS()
class UTMapFillByForEachPairUObjectHost : UObject
{
}

void FillByForEachPairUObject(TMap<int, UObject>& Result)
{
	TMap<int, UObject> Source;
	Source.Add(10, NewObject(GetTransientPackage(), UTMapFillByForEachPairUObjectHost::StaticClass(), FName("ForEach_Fill_0"), true));
	Source.Add(20, NewObject(GetTransientPackage(), UTMapFillByForEachPairUObjectHost::StaticClass(), FName("ForEach_Fill_1"), true));
	Source.Add(30, NewObject(GetTransientPackage(), UTMapFillByForEachPairUObjectHost::StaticClass(), FName("ForEach_Fill_2"), true));
	for (auto& __Pair : Source)
	{
		int Key = __Pair.Key;
		UObject Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}
/** @end */
