/**
 * @version v1
 * @summary An & TSet<UObject> is filled by range-for from a local source.
 * @topic Containers
 *
 * FillByForEachElementUObject
 */
/**
 * @begin FillByForEachElementUObject
 * @summary An & TSet<UObject> is filled by range-for from a local source.
 * @topic Containers
 */
UCLASS()
class UTSetFillByForEachElementUObjectHost : UObject
{
}

void FillByForEachElementUObject(TSet<UObject>& Result)
{
	TSet<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTSetFillByForEachElementUObjectHost::StaticClass(), FName("FillByForEachElement_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTSetFillByForEachElementUObjectHost::StaticClass(), FName("FillByForEachElement_1"), true));
	for (UObject Value : Source)
	{
		Result.Add(Value);
	}
}
/** @end */
