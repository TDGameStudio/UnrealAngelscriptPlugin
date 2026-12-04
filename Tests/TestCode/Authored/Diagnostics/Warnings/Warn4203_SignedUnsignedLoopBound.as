/**
 * @version v1
 * @summary Diagnostic check AS4203: Signed index compared against unsigned count.
 * @topic Diagnostics
 * @topic Warnings
 * @topic AS4203
 */
/**
 * @begin warn-site
 * @summary Annotated AS4203 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS4203: Signed index compared against unsigned count
int32 Diag_6_AS4203_WarnCase()
{
	int32 Value = 6;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS4203.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS4203 warnings
int32 Diag_6_AS4203_CleanCase()
{
	int32 Base = 6;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
