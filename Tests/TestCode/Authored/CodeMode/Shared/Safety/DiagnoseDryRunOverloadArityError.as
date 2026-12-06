/**
 * @version v1
 * @summary Verifies exact dry-run compile diagnostic reporting for wrong argument arity and incompatible overload parameter types.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:CompileFailed
 * @topic Cap:DryRunDiagnostics
 *
 * diagnose-dry-run-overload-arity-error
 */
/**
 * @begin diagnose-dry-run-overload-arity-error
 * @summary Invokes FJsonObject::SetNumberField with an invalid string value and wrong arity to verify overload diagnostic line mapping.
 * @topic CodeMode
 */
FJsonObject Report;
Report.SetStringField("stage", "overload-diagnostic");
Report.SetNumberField("badNumericValue", "not-a-number", 999);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
