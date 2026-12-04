/**
 * @version v1
 * @summary Explicitly typed foreach over a TArray visits each element.
 * @topic Containers
 *
 * ForeachOverArray
 */
/**
 * @begin ForeachOverArray
 * @summary Explicitly typed foreach over a TArray visits each element.
 * @topic Containers
 */
int ForeachOverArray()
{
	TArray<int> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(3);
	int Total = 0;
	for (int Value : Values)
	{
		Total += Value;
	}
	return Total;
}
/** @end */
