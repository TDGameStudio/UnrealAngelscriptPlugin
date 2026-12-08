/**
 * @version v1
 * @summary Verifies fail-closed rejection of a script interface contract declared inside a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-script-interface-contract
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
