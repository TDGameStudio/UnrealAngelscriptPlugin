/**
 * @summary Compile-fail verification for Preprocessor UnmatchedElseCompileFail (cf_else).
 * @topic Language, Preprocessor, CoreHost, CompileFail
 */

/**
 * @begin primary-reject
 * @summary Primary compile-fail check for UnmatchedElseCompileFail.
 */
#else
int32 Run_T1_Preprocessor_UnmatchedElseCompileFail_86() { return 86; }
#endif
/** @end */

/**
 * @begin secondary-reject
 * @summary Secondary compile-fail check for UnmatchedElseCompileFail.
 */
#endif
int32 Run_T1_Preprocessor_UnmatchedElseCompileFail_86_B() { return 86; }
/** @end */
