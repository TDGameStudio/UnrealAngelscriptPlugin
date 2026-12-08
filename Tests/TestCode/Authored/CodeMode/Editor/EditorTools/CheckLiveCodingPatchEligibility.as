/**
 * @version v1
 * @summary Performs a LiveCodingToolset pre-patch eligibility check verifying Live Coding state, PIE inactivity, and patchable module readiness.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * live-coding-toolset-patch-eligibility-and-module-guard
 */
/**
 * @begin check-live-coding-patch-eligibility
 * @summary Inspects ILiveCodingModule status, active PIE state, and pending UHT header edits before authorizing a Live Coding patch trigger.
 * @topic CodeMode
 */
FLiveCodingStatusInfo Status;
LiveCoding::GetStatus(Status);

bool bIsInPie = UEditorStatics::IsPlaying();
FJsonArray Blockers;

if (!Status.bIsEnabledForSession)
{
	Blockers.AddString("Live Coding is disabled for the current editor session.");
}
if (Status.bIsCompiling)
{
	Blockers.AddString("A Live Coding compile job is already in progress.");
}
if (bIsInPie)
{
	Blockers.AddString("PIE is currently active; stop Play-In-Editor before triggering a Live Coding patch.");
}
if (Status.bHasPendingUhtHeaderChanges)
{
	Blockers.AddString("Detected UCLASS/USTRUCT/UFUNCTION header changes requiring a full rebuild or restart.");
}
if (Status.PatchableModuleCount == 0)
{
	Blockers.AddString("No patchable C++ modules are registered with Live Coding.");
}

bool bEligible = (Blockers.Num() == 0);

FJsonObject Report;
Report.SetBoolField("eligibleForLiveCodingPatch", bEligible);
Report.SetBoolField("enabledForSession", Status.bIsEnabledForSession);
Report.SetBoolField("isCompiling", Status.bIsCompiling);
Report.SetBoolField("isInPie", bIsInPie);
Report.SetBoolField("hasPendingUhtChanges", Status.bHasPendingUhtHeaderChanges);
Report.SetNumberField("patchableModuleCount", Status.PatchableModuleCount);
Report.SetArrayField("blockers", Blockers);

UE_LOGFMT(LogAngelscript, Log, "LiveCodingToolset patch eligibility: eligible={} ({} blockers, {} patchable modules).", bEligible, Blockers.Num(), Status.PatchableModuleCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
