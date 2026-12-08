/**
 * @version v1
 * @summary Verifies fail-closed rejection of an AngelScript interface declaration inside a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-script-interface-in-transient-mod
 */
/**
 * @begin reject-script-interface-in-transient-mod
 * @summary Attempts to declare an AngelScript interface contract in FullSource mode so the type-declaration guard rejects it fail-closed.
 * @topic CodeMode
 */
interface ITransientInspector
{
	bool InspectTarget(FString TargetPath);
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient script interface declaration must fail closed before execution.");
}
/** @end */
