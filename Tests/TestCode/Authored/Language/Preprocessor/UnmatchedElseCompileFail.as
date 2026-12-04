/**
 * @version v1
 * @summary Compile-fail verification for Preprocessor UnmatchedElseCompileFail (cf_else).
 * @topic Language
 * @topic Preprocessor
 * @topic CompileFail
 *
 * primary-reject // Primary compile-fail check for UnmatchedElseCompileFail.
 * secondary-reject // Secondary compile-fail check for UnmatchedElseCompileFail.
 */
/**
 * @begin primary-reject
 * @summary Primary compile-fail check for UnmatchedElseCompileFail.
 * @topic Language
 */
#else
int32 Run_T1_Preprocessor_UnmatchedElseCompileFail_86() { return 86; }
#endif
/** @end */
/**
 * @begin secondary-reject
 * @summary Secondary compile-fail check for UnmatchedElseCompileFail.
 * @topic Language
 */
#endif
int32 Run_T1_Preprocessor_UnmatchedElseCompileFail_86_B() { return 86; }
/** @end */
