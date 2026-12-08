/**
 * @version v1
 * @summary An & TMap<int, UObject> Adds one pair so Find can hit a new key.
 * @topic Containers
 *
 * MutateFindValueReturnsStoredValueUObject
 */
/**
 * @begin MutateFindValueReturnsStoredValueUObject
 * @summary An & TMap<int, UObject> Adds one pair so Find can hit a new key.
 * @topic Containers
 */
UCLASS()
class UTMapMutateFindValueReturnsStoredValueUObjectHost : UObject
{
}

void MutateFindValueReturnsStoredValueUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapMutateFindValueReturnsStoredValueUObjectHost::StaticClass(), FName("FindValue_Mutate"), true));
}
/** @end */
