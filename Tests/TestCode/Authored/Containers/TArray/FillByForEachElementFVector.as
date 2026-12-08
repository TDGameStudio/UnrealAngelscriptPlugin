/**
 * @version v1
 * @summary An & TArray<FVector> is filled by range-for from a local source.
 * @topic Containers
 *
 * FillByForEachElementFVector
 */
/**
 * @begin FillByForEachElementFVector
 * @summary An & TArray<FVector> is filled by range-for from a local source.
 * @topic Containers
 */
void FillByForEachElementFVector(TArray<FVector>& Result)
{
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Source.Add(FVector(0.0f, 0.0f, 1.0f));
	for (FVector Value : Source)
	{
		Result.Add(Value);
	}
}
/** @end */
