/**
 * @version v1
 * @summary ModuleCache persistence and CacheV2 coverage for CacheV2_StructLayoutInvalidatesDependent.
 * @topic ModuleCache
 */
/**
 * @begin baseline
 * @summary Baseline cached module for CacheV2_StructLayoutInvalidatesDependent.
 * @topic ModuleCache
 */
int32 MC_9_CacheV2_StructLa_Alpha(int32 X) { return X + 9; }
int32 MC_9_CacheV2_StructLa_Beta(int32 X) { return MC_9_CacheV2_StructLa_Alpha(X) * 2; }
/** @end */
/**
 * @begin reordered-edit
 * @parent baseline
 * @summary Sibling reorder and body edit for CacheV2_StructLayoutInvalidatesDependent.
 * @topic ModuleCache
 */
int32 MC_9_CacheV2_StructLa_Beta(int32 X) { return MC_9_CacheV2_StructLa_Alpha(X) * 2; }
int32 MC_9_CacheV2_StructLa_Alpha(int32 X) { return X + 10; }
/** @end */
/**
 * @begin incremental-v3
 * @parent reordered-edit
 * @summary Incremental function reuse step for CacheV2_StructLayoutInvalidatesDependent.
 * @topic ModuleCache
 */
int32 MC_9_CacheV2_StructLa_Alpha(int32 X) { return X + 10; }
int32 MC_9_CacheV2_StructLa_Beta(int32 X) { return MC_9_CacheV2_StructLa_Alpha(X) * 3; }
/** @end */
