/**
 * @version v1
 * @summary Diagnostic check AS4206: Statement after unconditional return.
 * @topic Diagnostics
 * @topic Warnings
 * @topic AS4206
 */
/**
 * @begin warn-site
 * @summary Annotated AS4206 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS4206: Statement after unconditional return
int32 Diag_13_AS4206_WarnCase()
{
	int32 Value = 13;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS4206.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS4206 warnings
int32 Diag_13_AS4206_CleanCase()
{
	int32 Base = 13;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
