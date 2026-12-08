/**
 * @version v1
 * @summary Audits UEditorExperimentalSettings to flag unapproved experimental UE5 editor features enabled on a developer workstation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * verify-editor-experimental-and-beta-plugin-guardrails
 */
/**
 * @begin verify-editor-experimental-and-beta-plugin-guardrails
 * @summary Diffs UEditorExperimentalSettings boolean flags against an approved studio allowlist to prevent experimental serialization drift.
 * @topic CodeMode
 */
UObject ExperimentalCdo = Reflection::FindDefaultObjectByClassPath("/Script/UnrealEd.EditorExperimentalSettings");
if (ExperimentalCdo == nullptr)
{
	Throw("UEditorExperimentalSettings CDO is unavailable.");
}

TSet<FString> ApprovedExperimentalFlags;
ApprovedExperimentalFlags.Add("bEnableCookOnTheSide");
ApprovedExperimentalFlags.Add("bProceduralFoliage");

TMap<FString, bool> EnabledFlags;
Reflection::CollectEnabledBoolProperties(ExperimentalCdo, EnabledFlags);

FJsonArray UnapprovedEnabled;
FJsonArray ApprovedEnabled;

for (auto& __Pair : EnabledFlags)
{
	auto PropName = __Pair.Key;
	auto bIsEnabled = __Pair.Value;
	if (!bIsEnabled)
	{
		continue;
	}

	if (ApprovedExperimentalFlags.Contains(PropName))
	{
		ApprovedEnabled.AddString(PropName);
	}
	else
	{
		FJsonObject Violation;
		Violation.SetStringField("experimentalFlag", PropName);
		Violation.SetStringField("risk", "May introduce incompatible asset serialization or unstable editor UX across the team");
		UnapprovedEnabled.AddObject(Violation);
	}
}

bool bCompliant = UnapprovedEnabled.Num() == 0;
FJsonObject Report;
Report.SetBoolField("experimentalGuardrailsPassed", bCompliant);
Report.SetNumberField("approvedEnabledCount", ApprovedEnabled.Num());
Report.SetNumberField("unapprovedEnabledCount", UnapprovedEnabled.Num());
Report.SetArrayField("approvedEnabledFlags", ApprovedEnabled);
Report.SetArrayField("unapprovedEnabledFlags", UnapprovedEnabled);

if (!bCompliant)
{
	UE_LOGFMT(LogAngelscript, Warning, "Experimental settings guardrail failed: {} unapproved experimental editor flags are enabled.", UnapprovedEnabled.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Experimental settings guardrail passed ({} approved flags enabled, 0 unapproved).", ApprovedEnabled.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
