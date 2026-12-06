/**
 * @version v1
 * @summary Validates that a clean script compiled under bCompileOnly dry-run succeeds with zero runtime session or log side effects.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:DryRunDiagnostics
 *
 * verify-dry-run-compile-only-zero-side-effects
 */
/**
 * @begin verify-dry-run-compile-only-zero-side-effects
 * @summary Performs valid type-checked reflection and session calls that must only execute when bCompileOnly is false, verifying dry-run isolation.
 * @topic CodeMode
 */
TArray<UClass> ActorClasses;
UClass::GetAllSubclassesOf(AActor::StaticClass(), ActorClasses);

CodeMode::SessionSet("dry_run_side_effect_probe", "executed");

FJsonObject Report;
Report.SetBoolField("executedRuntimeBody", true);
Report.SetNumberField("actorClassCount", ActorClasses.Num());

Log(f"Runtime body executed with {ActorClasses.Num()} actor classes (must not run during bCompileOnly dry-run).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
