/**
 * @version v1
 * @summary A const& TArray<UObject> reports MoveAssignFrom handle count.
 * @topic Containers
 *
 * ReadMoveAssignFromUObject
 */
/**
 * @begin ReadMoveAssignFromUObject
 * @summary A const& TArray<UObject> reports MoveAssignFrom handle count.
 * @topic Containers
 */
bool ReadMoveAssignFromUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 2 && Values[0] != nullptr && Values[1] != nullptr;
}
/** @end */
