/**
 * @version v1
 * @summary An & TSet<FName> is filled by range-for from a local source.
 * @topic Containers
 *
 * FillByForEachElementFName
 */
/**
 * @begin FillByForEachElementFName
 * @summary An & TSet<FName> is filled by range-for from a local source.
 * @topic Containers
 */
void FillByForEachElementFName(TSet<FName>& Result)
{
	TSet<FName> Source;
	Source.Add(FName("Red"));
	Source.Add(FName("Green"));
	for (FName Value : Source)
	{
		Result.Add(Value);
	}
}
/** @end */
