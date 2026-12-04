/**
 * @version v1
 * @summary Compile-fail verification for Preprocessor MissingEndifCompileFail (cf_endif).
 * @topic Language
 * @topic Preprocessor
 * @topic CompileFail
 *
 * primary-reject // Primary compile-fail check for MissingEndifCompileFail.
 * secondary-reject // Secondary compile-fail check for MissingEndifCompileFail.
 */
/**
 * @begin primary-reject
 * @summary Primary compile-fail check for MissingEndifCompileFail.
 * @topic Language
 */
#if EDITOR
int32 Run_T1_Preprocessor_MissingEndifCompileFail_85() { return 85; }
// intentionally missing #endif
/** @end */
/**
 * @begin secondary-reject
 * @summary Secondary compile-fail check for MissingEndifCompileFail.
 * @topic Language
 */
#if TEST
#if EDITOR
int32 Run_T1_Preprocessor_MissingEndifCompileFail_85_B() { return 85; }
#endif
/** @end */
