/**
 * @version v1
 * @summary Diagnostic check AS4201: Implicit narrowing from float64 to float32.
 * @topic Diagnostics
 * @topic Warnings
 * @topic AS4201
 */
/**
 * @begin warn-site
 * @summary Annotated AS4201 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS4201: Implicit narrowing from float64 to float32
int32 Diag_2_AS4201_WarnCase()
{
	int32 Value = 2;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS4201.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS4201 warnings
int32 Diag_2_AS4201_CleanCase()
{
	int32 Base = 2;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
