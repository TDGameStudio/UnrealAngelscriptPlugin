/**
 * @version v1
 * @summary An & TMap<int, UObject> is filled so Find can copy stored handles.
 * @topic Containers
 *
 * FillByFindValueReturnsStoredValueUObject
 */
/**
 * @begin FillByFindValueReturnsStoredValueUObject
 * @summary An & TMap<int, UObject> is filled so Find can copy stored handles.
 * @topic Containers
 */
UCLASS()
class UTMapFillByFindValueReturnsStoredValueUObjectHost : UObject
{
}

void FillByFindValueReturnsStoredValueUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapFillByFindValueReturnsStoredValueUObjectHost::StaticClass(), FName("FindValue_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapFillByFindValueReturnsStoredValueUObjectHost::StaticClass(), FName("FindValue_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapFillByFindValueReturnsStoredValueUObjectHost::StaticClass(), FName("FindValue_Fill_2"), true));
}
/** @end */
