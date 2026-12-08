/**
 * @version v1
 * @summary Verifies fail-closed rejection of a USTRUCT declaration inside a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-ustruct-payload-declaration
 */
/**
 * @begin reject-transient-ustruct-payload-declaration
 * @summary Attempts to declare a USTRUCT audit row type in FullSource mode to verify UScriptStruct registration is blocked fail-closed.
 * @topic CodeMode
 */
USTRUCT()
struct FTransientAuditRow
{
	UPROPERTY()
	FString AssetPath;

	UPROPERTY()
	int32 WarningCount = 0;
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient USTRUCT declaration must fail closed before execution.");
}
/** @end */
