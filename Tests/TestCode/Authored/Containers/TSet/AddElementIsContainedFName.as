/**
 * @version v1
 * @summary Add grows Num for new FName members only.
 * @topic Containers
 *
 * AddElementIsContainedFName
 */
/**
 * @begin AddElementIsContainedFName
 * @summary Add grows Num for new FName members only.
 * @topic Containers
 */
bool AddElementIsContainedFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	Values.Add(FName("Green"));
	return Values.Num() == 2 && Values.Contains(FName("Red")) && Values.Contains(FName("Green"));
}
/** @end */
