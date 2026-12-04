/**
 * @version v1
 * @summary ModuleCache persistence and CacheV2 coverage for CacheV2_Overlay1MBCompression.
 * @topic ModuleCache
 */
/**
 * @begin baseline
 * @summary Baseline cached module for CacheV2_Overlay1MBCompression.
 * @topic ModuleCache
 */
int32 MC_14_CacheV2_Overlay1_Alpha(int32 X) { return X + 14; }
int32 MC_14_CacheV2_Overlay1_Beta(int32 X) { return MC_14_CacheV2_Overlay1_Alpha(X) * 2; }
/** @end */
/**
 * @begin reordered-edit
 * @parent baseline
 * @summary Sibling reorder and body edit for CacheV2_Overlay1MBCompression.
 * @topic ModuleCache
 */
int32 MC_14_CacheV2_Overlay1_Beta(int32 X) { return MC_14_CacheV2_Overlay1_Alpha(X) * 2; }
int32 MC_14_CacheV2_Overlay1_Alpha(int32 X) { return X + 15; }
/** @end */
/**
 * @begin incremental-v3
 * @parent reordered-edit
 * @summary Incremental function reuse step for CacheV2_Overlay1MBCompression.
 * @topic ModuleCache
 */
int32 MC_14_CacheV2_Overlay1_Alpha(int32 X) { return X + 15; }
int32 MC_14_CacheV2_Overlay1_Beta(int32 X) { return MC_14_CacheV2_Overlay1_Alpha(X) * 3; }
/** @end */
