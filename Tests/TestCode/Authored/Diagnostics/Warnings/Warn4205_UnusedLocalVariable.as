/**
 * @version v1
 * @summary Diagnostic check AS4205: Declared local variable is never read.
 * @topic Diagnostics
 * @topic Warnings
 * @topic AS4205
 */
/**
 * @begin warn-site
 * @summary Annotated AS4205 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS4205: Declared local variable is never read
int32 Diag_10_AS4205_WarnCase()
{
	int32 Value = 10;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS4205.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS4205 warnings
int32 Diag_10_AS4205_CleanCase()
{
	int32 Base = 10;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
