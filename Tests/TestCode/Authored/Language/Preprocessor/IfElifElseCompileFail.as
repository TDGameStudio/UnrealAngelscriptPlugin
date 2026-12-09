/**
 * @summary Compile-fail cases for IfElifElse.
 * @topic Language, Preprocessor, CoreHost, CompileFail
 */

/**
 * @begin invalid-missing-endif
 * @summary A #if chain must close with #endif.
 * @topic Negative, SourceOnly
 */
int Test()
{
#if FLAG
	return 1;
#else
	return 0;
}
/** @end */

/**
 * @begin invalid-elif-without-if
 * @summary Elif cannot appear without an open if.
 * @topic Negative, SourceOnly
 */
int Test()
{
#elif FLAG
	return 1;
#endif
	return 0;
}
/** @end */

/**
 * @begin invalid-endif-without-if
 * @summary Endif cannot appear without an open if.
 * @topic Negative, SourceOnly
 */
int Test()
{
#endif
	return 0;
}
/** @end */
