/**
 * @summary Verifies fail-closed rejection of a script interface contract declared inside a transient Code Mode module.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:GuardReject, Cap:TypeDeclarationGuard
 */

/**
 * @begin reject-transient-script-interface-contract
 * @summary Declares an AngelScript interface with visitor methods in FullSource mode so transient type guards reject it fail-closed.
 * @topic CodeMode
 */
interface ITransientAuditVisitor
{
	void VisitActorName(const FString& ActorName);
	int32 GetVisitedCount() const;
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient script interface declaration must be rejected fail-closed.");
}
/** @end */
