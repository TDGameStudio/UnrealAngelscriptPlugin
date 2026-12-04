/**
 * @version v1
 * @summary Diagnostic check AS8006: Duplicate constant case value in switch.
 * @topic Diagnostics
 * @topic StaticChecks
 * @topic AS8006
 */
/**
 * @begin warn-site
 * @summary Annotated AS8006 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS8006: Duplicate constant case value in switch
int32 Diag_37_AS8006_WarnCase()
{
	int32 Value = 37;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS8006.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS8006 warnings
int32 Diag_37_AS8006_CleanCase()
{
	int32 Base = 37;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
