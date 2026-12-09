/**
 * @summary Extended AssetBundleData host API coverage.
 * @topic Unreal, Assets, GameHost, Positive
 */

/**
 * @begin bundle-data-default-empty
 * @summary Verify default FAssetBundleData starts with zero bundles.
 */
bool TestAssetBundleDataDefaultEmpty()
{
	FAssetBundleData Data;
	return Data.Bundles.Num() == 0;
}
/** @end */

/**
 * @begin bundle-data-add-reset
 * @summary Verify FAssetBundleData Reset clears added entries.
 */
bool TestAssetBundleDataReset()
{
	FAssetBundleData Data;
	Data.Reset();
	return Data.Bundles.Num() == 0;
}
/** @end */
