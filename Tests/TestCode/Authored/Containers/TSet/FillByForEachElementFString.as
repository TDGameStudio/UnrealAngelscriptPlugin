/**
 * @version v1
 * @summary An & TSet<FString> is filled by range-for from a local source.
 * @topic Containers
 *
 * FillByForEachElementFString
 */
/**
 * @begin FillByForEachElementFString
 * @summary An & TSet<FString> is filled by range-for from a local source.
 * @topic Containers
 */
void FillByForEachElementFString(TSet<FString>& Result)
{
	TSet<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	for (FString Value : Source)
	{
		Result.Add(Value);
	}
}
/** @end */
