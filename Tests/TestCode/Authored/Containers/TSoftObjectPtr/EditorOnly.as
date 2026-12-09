/**
 * @summary Editor-only TSoftObjectPtr synchronous load test.
 * @topic Containers, TSoftObjectPtr, EditorHost, Positive, UObject
 */

/**
 * @begin EditorOnlyLoadSynchronous
 * @summary EditorOnlyLoadSynchronous of a live UObject CDO returns that CDO; empty stays null.
 */
bool EditorOnlyLoadSynchronous()
{
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	TSoftObjectPtr<UObject> ObjectRef = LiveCdo;
	UObject Loaded = ObjectRef.EditorOnlyLoadSynchronous();
	TSoftObjectPtr<UObject> Empty;
	UObject EmptyLoaded = Empty.EditorOnlyLoadSynchronous();
	return Loaded == LiveCdo && EmptyLoaded == nullptr;
}

bool Verify_EditorOnlyLoadSynchronous()
{
	return EditorOnlyLoadSynchronous();
}
/** @end */
