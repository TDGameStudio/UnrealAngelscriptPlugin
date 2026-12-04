/**
 * @version v1
 * @summary ModuleCache persistence and CacheV2 coverage for CacheV2_CorruptMagicHeaderFallback.
 * @topic ModuleCache
 */
/**
 * @begin baseline
 * @summary Baseline cached module for CacheV2_CorruptMagicHeaderFallback.
 * @topic ModuleCache
 */
int32 MC_20_CacheV2_CorruptM_Alpha(int32 X) { return X + 20; }
int32 MC_20_CacheV2_CorruptM_Beta(int32 X) { return MC_20_CacheV2_CorruptM_Alpha(X) * 2; }
/** @end */
/**
 * @begin reordered-edit
 * @parent baseline
 * @summary Sibling reorder and body edit for CacheV2_CorruptMagicHeaderFallback.
 * @topic ModuleCache
 */
int32 MC_20_CacheV2_CorruptM_Beta(int32 X) { return MC_20_CacheV2_CorruptM_Alpha(X) * 2; }
int32 MC_20_CacheV2_CorruptM_Alpha(int32 X) { return X + 21; }
/** @end */
/**
 * @begin incremental-v3
 * @parent reordered-edit
 * @summary Incremental function reuse step for CacheV2_CorruptMagicHeaderFallback.
 * @topic ModuleCache
 */
int32 MC_20_CacheV2_CorruptM_Alpha(int32 X) { return X + 21; }
int32 MC_20_CacheV2_CorruptM_Beta(int32 X) { return MC_20_CacheV2_CorruptM_Alpha(X) * 3; }
/** @end */
