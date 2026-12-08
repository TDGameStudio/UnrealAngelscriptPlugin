/**
 * @version v1
 * @summary An & TSet<UObject> is filled by Add including a skipped duplicate identity.
 * @topic Containers
 *
 * FillByAddDuplicateIgnoredUObject
 */
/**
 * @begin FillByAddDuplicateIgnoredUObject
 * @summary An & TSet<UObject> is filled by Add including a skipped duplicate identity.
 * @topic Containers
 */
UCLASS()
class UTSetFillByAddDuplicateIgnoredUObjectHost : UObject
{
}

void FillByAddDuplicateIgnoredUObject(TSet<UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTSetFillByAddDuplicateIgnoredUObjectHost::StaticClass(), FName("FillByAddDuplicateIgnored_0"), true);
	Result.Add(First);
	Result.Add(First);
}
/** @end */
