/**
 * @summary TryLoad on a nonexistent asset path triggers runtime guard.
 * @topic Containers, SoftObjectPath, GameHost, RuntimeFail
 */

/**
 * @begin TryLoadMissingAssetThrows
 * @summary TryLoad on a nonexistent asset path triggers runtime guard.
 */
bool TryLoadMissingAssetThrows()
{
	FSoftObjectPath Missing("/Game/NonExistent/MissingAsset.MissingAsset");
	UObject Loaded = Missing.TryLoad();
	if (Loaded == nullptr)
	{
		Throw("TryLoad failed for missing asset path");
	}
	return false;
}
/** @end */
