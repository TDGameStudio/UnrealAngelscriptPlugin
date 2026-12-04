/**
 * @version v1
 * @summary Diagnostic check AS4207: Direct double-precision inequality comparison.
 * @topic Diagnostics
 * @topic Warnings
 * @topic AS4207
 */
/**
 * @begin warn-site
 * @summary Annotated AS4207 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS4207: Direct double-precision inequality comparison
int32 Diag_17_AS4207_WarnCase()
{
	int32 Value = 17;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS4207.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS4207 warnings
int32 Diag_17_AS4207_CleanCase()
{
	int32 Base = 17;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
