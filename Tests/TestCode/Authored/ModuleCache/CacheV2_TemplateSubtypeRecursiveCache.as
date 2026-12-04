/**
 * @version v1
 * @summary ModuleCache persistence and CacheV2 coverage for CacheV2_TemplateSubtypeRecursiveCache.
 * @topic ModuleCache
 */
/**
 * @begin baseline
 * @summary Baseline cached module for CacheV2_TemplateSubtypeRecursiveCache.
 * @topic ModuleCache
 */
int32 MC_11_CacheV2_Template_Alpha(int32 X) { return X + 11; }
int32 MC_11_CacheV2_Template_Beta(int32 X) { return MC_11_CacheV2_Template_Alpha(X) * 2; }
/** @end */
/**
 * @begin reordered-edit
 * @parent baseline
 * @summary Sibling reorder and body edit for CacheV2_TemplateSubtypeRecursiveCache.
 * @topic ModuleCache
 */
int32 MC_11_CacheV2_Template_Beta(int32 X) { return MC_11_CacheV2_Template_Alpha(X) * 2; }
int32 MC_11_CacheV2_Template_Alpha(int32 X) { return X + 12; }
/** @end */
/**
 * @begin incremental-v3
 * @parent reordered-edit
 * @summary Incremental function reuse step for CacheV2_TemplateSubtypeRecursiveCache.
 * @topic ModuleCache
 */
int32 MC_11_CacheV2_Template_Alpha(int32 X) { return X + 12; }
int32 MC_11_CacheV2_Template_Beta(int32 X) { return MC_11_CacheV2_Template_Alpha(X) * 3; }
/** @end */
