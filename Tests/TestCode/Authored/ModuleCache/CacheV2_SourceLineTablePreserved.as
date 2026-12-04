/**
 * @version v1
 * @summary ModuleCache persistence and CacheV2 coverage for CacheV2_SourceLineTablePreserved.
 * @topic ModuleCache
 */
/**
 * @begin baseline
 * @summary Baseline cached module for CacheV2_SourceLineTablePreserved.
 * @topic ModuleCache
 */
int32 MC_34_CacheV2_SourceLi_Alpha(int32 X) { return X + 34; }
int32 MC_34_CacheV2_SourceLi_Beta(int32 X) { return MC_34_CacheV2_SourceLi_Alpha(X) * 2; }
/** @end */
/**
 * @begin reordered-edit
 * @parent baseline
 * @summary Sibling reorder and body edit for CacheV2_SourceLineTablePreserved.
 * @topic ModuleCache
 */
int32 MC_34_CacheV2_SourceLi_Beta(int32 X) { return MC_34_CacheV2_SourceLi_Alpha(X) * 2; }
int32 MC_34_CacheV2_SourceLi_Alpha(int32 X) { return X + 35; }
/** @end */
/**
 * @begin incremental-v3
 * @parent reordered-edit
 * @summary Incremental function reuse step for CacheV2_SourceLineTablePreserved.
 * @topic ModuleCache
 */
int32 MC_34_CacheV2_SourceLi_Alpha(int32 X) { return X + 35; }
int32 MC_34_CacheV2_SourceLi_Beta(int32 X) { return MC_34_CacheV2_SourceLi_Alpha(X) * 3; }
/** @end */
