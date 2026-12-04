/**
 * @version v1
 * @summary ModuleCache persistence and CacheV2 coverage for CacheV2_SchemaVersionMismatchRebuild.
 * @topic ModuleCache
 */
/**
 * @begin baseline
 * @summary Baseline cached module for CacheV2_SchemaVersionMismatchRebuild.
 * @topic ModuleCache
 */
int32 MC_17_CacheV2_SchemaVe_Alpha(int32 X) { return X + 17; }
int32 MC_17_CacheV2_SchemaVe_Beta(int32 X) { return MC_17_CacheV2_SchemaVe_Alpha(X) * 2; }
/** @end */
/**
 * @begin reordered-edit
 * @parent baseline
 * @summary Sibling reorder and body edit for CacheV2_SchemaVersionMismatchRebuild.
 * @topic ModuleCache
 */
int32 MC_17_CacheV2_SchemaVe_Beta(int32 X) { return MC_17_CacheV2_SchemaVe_Alpha(X) * 2; }
int32 MC_17_CacheV2_SchemaVe_Alpha(int32 X) { return X + 18; }
/** @end */
/**
 * @begin incremental-v3
 * @parent reordered-edit
 * @summary Incremental function reuse step for CacheV2_SchemaVersionMismatchRebuild.
 * @topic ModuleCache
 */
int32 MC_17_CacheV2_SchemaVe_Alpha(int32 X) { return X + 18; }
int32 MC_17_CacheV2_SchemaVe_Beta(int32 X) { return MC_17_CacheV2_SchemaVe_Alpha(X) * 3; }
/** @end */
