/**
 * @version v1
 * @summary Compile-fail verification for Literals InvalidHexLiteralCompileFail (cf_hex).
 * @topic Language
 * @topic Literals
 * @topic CompileFail
 *
 * primary-reject // Primary compile-fail check for InvalidHexLiteralCompileFail.
 * secondary-reject // Secondary compile-fail check for InvalidHexLiteralCompileFail.
 */
/**
 * @begin primary-reject
 * @summary Primary compile-fail check for InvalidHexLiteralCompileFail.
 * @topic Language
 */
int32 Run_T1_Literals_InvalidHexLiteralCompileFail_100()
{
	int32 Bad = 0xZZ100;
	return Bad;
}
/** @end */
/**
 * @begin secondary-reject
 * @summary Secondary compile-fail check for InvalidHexLiteralCompileFail.
 * @topic Language
 */
int32 Run_T1_Literals_InvalidHexLiteralCompileFail_100_B()
{
	int32 Bad = 0b1020;
	return Bad;
}
/** @end */
