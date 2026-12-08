/**
 * @version v1
 * @summary Validates that a clean script compiled under bCompileOnly dry-run succeeds with zero runtime session or log side effects.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DryRunDiagnostics
 *
 * verify-dry-run-compile-only-zero-side-effects
 */
/**
 * @begin verify-dry-run-compile-only-zero-side-effects
 * @summary Performs valid type-checked reflection and session calls that must only execute when bCompileOnly is false, verifying dry-run isolation.
 * @topic CodeMode
 */
TArray<UClass> AllRegistered_ActorClasses;
UClass::GetAllClasses(AllRegistered_ActorClasses);
TArray<UClass> ActorClasses;
for (int32 SubIdx = 0; SubIdx < AllRegistered_ActorClasses.Num(); ++SubIdx)
{
	UClass Candidate = AllRegistered_ActorClasses[SubIdx];
	if (Candidate != nullptr && Candidate.IsChildOf(AActor::StaticClass()))
	{
		ActorClasses.Add(Candidate);
	}
}

CodeMode::SessionSet("dry_run_side_effect_probe", "executed");

FJsonObject Report;
Report.SetBoolField("executedRuntimeBody", true);
Report.SetNumberField("actorClassCount", ActorClasses.Num());

UE_LOGFMT(LogAngelscript, Log, "Runtime body executed with {} actor classes (must not run during bCompileOnly dry-run).", ActorClasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
