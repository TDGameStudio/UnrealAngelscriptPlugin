/**
 * @version v1
 * @summary TryLoad on a nonexistent asset path triggers runtime guard.
 * @topic Containers
 * @topic SoftObjectPath
 * @topic RuntimeFail
 *
 * TryLoadMissingAssetThrows // runtime failure observation
 */
/**
 * @begin TryLoadMissingAssetThrows
 * @summary TryLoad on a nonexistent asset path triggers runtime guard.
 * @topic Containers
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
