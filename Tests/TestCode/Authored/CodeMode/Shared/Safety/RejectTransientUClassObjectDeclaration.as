/**
 * @summary Verifies fail-closed rejection of a UCLASS UObject subclass declared inside a transient Code Mode module.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:GuardReject, Cap:TypeDeclarationGuard
 */

/**
 * @begin reject-transient-uclass-object-declaration
 * @summary Attempts to declare a reflected UObject payload class in FullSource mode so transient module type guards reject it fail-closed.
 * @topic CodeMode
 */
UCLASS()
class UTransientAuditPayload : UObject
{
	UPROPERTY()
	FString TagName = "transient";
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient UObject subclass declaration must fail closed before execution.");
}
/** @end */
