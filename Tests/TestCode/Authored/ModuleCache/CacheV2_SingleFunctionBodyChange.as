/**
 * @version v1
 * @summary ModuleCache persistence and CacheV2 coverage for CacheV2_SingleFunctionBodyChange.
 * @topic ModuleCache
 */
/**
 * @begin baseline
 * @summary Baseline cached module for CacheV2_SingleFunctionBodyChange.
 * @topic ModuleCache
 */
int32 MC_4_CacheV2_SingleFu_Alpha(int32 X) { return X + 4; }
int32 MC_4_CacheV2_SingleFu_Beta(int32 X) { return MC_4_CacheV2_SingleFu_Alpha(X) * 2; }
/** @end */
/**
 * @begin reordered-edit
 * @parent baseline
 * @summary Sibling reorder and body edit for CacheV2_SingleFunctionBodyChange.
 * @topic ModuleCache
 */
int32 MC_4_CacheV2_SingleFu_Beta(int32 X) { return MC_4_CacheV2_SingleFu_Alpha(X) * 2; }
int32 MC_4_CacheV2_SingleFu_Alpha(int32 X) { return X + 5; }
/** @end */
/**
 * @begin incremental-v3
 * @parent reordered-edit
 * @summary Incremental function reuse step for CacheV2_SingleFunctionBodyChange.
 * @topic ModuleCache
 */
int32 MC_4_CacheV2_SingleFu_Alpha(int32 X) { return X + 5; }
int32 MC_4_CacheV2_SingleFu_Beta(int32 X) { return MC_4_CacheV2_SingleFu_Alpha(X) * 3; }
/** @end */
