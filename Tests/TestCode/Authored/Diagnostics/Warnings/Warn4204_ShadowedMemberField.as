/**
 * @version v1
 * @summary Diagnostic check AS4204: Local variable shadows class member field.
 * @topic Diagnostics
 * @topic Warnings
 * @topic AS4204
 */
/**
 * @begin warn-site
 * @summary Annotated AS4204 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS4204: Local variable shadows class member field
int32 Diag_9_AS4204_WarnCase()
{
	int32 Value = 9;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS4204.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS4204 warnings
int32 Diag_9_AS4204_CleanCase()
{
	int32 Base = 9;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
