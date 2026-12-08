/**
 * @version v1
 * @summary Guards a mutating workflow against read-only Code Mode execution policy and returns a structured refusal report when blocked.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AccessPolicyGuard
 *
 * guard-read-only-mode-against-mutating-workflow
 */
/**
 * @begin guard-read-only-mode-against-mutating-workflow
 * @summary Queries CodeMode::IsReadOnly before performing state mutation so read-only sessions cleanly refuse edits without partial changes.
 * @topic CodeMode
 */
bool bReadOnlyMode = CodeMode::IsReadOnly();

FJsonObject Report;
Report.SetBoolField("isReadOnly", bReadOnlyMode);

if (bReadOnlyMode)
{
	Report.SetBoolField("mutationPerformed", false);
	Report.SetStringField("refusalReason", "MutationBlockedByReadOnlyPolicy");
	UE_LOGFMT(LogAngelscript, Warning, "Blocked mutating workflow because active Code Mode session is read-only.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
else
{
	CodeMode::SessionSet("access_guard_mutation_ok", "true");
	Report.SetBoolField("mutationPerformed", true);
	Report.SetStringField("refusalReason", "");
	UE_LOGFMT(LogAngelscript, Log, "Session permits mutation; recorded access guard state update.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
