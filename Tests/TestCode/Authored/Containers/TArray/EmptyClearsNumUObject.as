/**
 * @version v1
 * @summary Empty clears UObject Num to 0 and Empty(8) retains Max of at least 8.
 * @topic Containers
 *
 * EmptyClearsNumUObject
 */
/**
 * @begin EmptyClearsNumUObject
 * @summary Empty clears UObject Num to 0 and Empty(8) retains Max of at least 8.
 * @topic Containers
 */
UCLASS()
class UTArrayEmptyClearsNumUObjectHost : UObject
{
}

bool EmptyClearsNumUObject()
{
	TArray<UObject> Values;
	Values.Add(NewObject(GetTransientPackage(), UTArrayEmptyClearsNumUObjectHost::StaticClass(), FName("EmptyClears_0"), true));
	Values.Add(NewObject(GetTransientPackage(), UTArrayEmptyClearsNumUObjectHost::StaticClass(), FName("EmptyClears_1"), true));
	Values.Empty();
	bool bDefaultEmpty = Values.IsEmpty() && Values.Num() == 0;
	Values.Add(NewObject(GetTransientPackage(), UTArrayEmptyClearsNumUObjectHost::StaticClass(), FName("EmptyClears_Again"), true));
	Values.Empty(8);
	return bDefaultEmpty && Values.IsEmpty() && Values.Max() >= 8;
}
/** @end */
