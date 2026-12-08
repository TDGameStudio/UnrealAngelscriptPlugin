/**
 * @version v1
 * @summary An & TArray<FLinearColor> keeps existing slots and Add appends Blue.
 * @topic Containers
 *
 * MutateFLinearColorArray
 */
/**
 * @begin MutateFLinearColorArray
 * @summary An & TArray<FLinearColor> keeps existing slots and Add appends Blue.
 * @topic Containers
 */
void MutateFLinearColorArray(TArray<FLinearColor>& Values)
{
	Values.Add(FLinearColor::Blue);
}
/** @end */
