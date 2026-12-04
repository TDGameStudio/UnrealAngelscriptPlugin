/**
 * @version v1
 * @summary Diagnostic check AS4208: Implicit float-to-int truncation warning.
 * @topic Diagnostics
 * @topic Warnings
 * @topic AS4208
 */
/**
 * @begin warn-site
 * @summary Annotated AS4208 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS4208: Implicit float-to-int truncation warning
int32 Diag_20_AS4208_WarnCase()
{
	int32 Value = 20;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS4208.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS4208 warnings
int32 Diag_20_AS4208_CleanCase()
{
	int32 Base = 20;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
