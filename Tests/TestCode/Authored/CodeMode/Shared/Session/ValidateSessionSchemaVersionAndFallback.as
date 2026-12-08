/**
 * @version v1
 * @summary Validates a stored SessionId schema version tag and performs a safe reset fallback when stale session state is detected.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionScratchpad
 *
 * validate-session-schema-version-and-fallback
 */
/**
 * @begin validate-session-schema-version-and-fallback
 * @summary Checks SessionGet for an expected schema version token, clears outdated session state on mismatch, and writes fresh defaults.
 * @topic CodeMode
 */
FString ExpectedSchema = "audit-schema-v2";
bool bHadSchema = CodeMode::SessionHas("schema_version");
FString PriorSchema = bHadSchema ? CodeMode::SessionGet("schema_version") : "";
bool bResetTriggered = false;

if (!bHadSchema || PriorSchema != ExpectedSchema)
{
	CodeMode::SessionClear();
	CodeMode::SessionSet("schema_version", ExpectedSchema);
	CodeMode::SessionSet("phase", "initialized");
	bResetTriggered = true;
	UE_LOGFMT(LogAngelscript, Warning, "Session schema mismatch (prior='{}', expected='{}'); reset scratchpad.", PriorSchema, ExpectedSchema);
}

FString ActiveSchema = CodeMode::SessionGet("schema_version");
FString ActivePhase = CodeMode::SessionGet("phase");

FJsonObject Report;
Report.SetBoolField("hadPriorSchema", bHadSchema);
Report.SetStringField("priorSchema", PriorSchema);
Report.SetBoolField("resetTriggered", bResetTriggered);
Report.SetStringField("activeSchema", ActiveSchema);
Report.SetStringField("activePhase", ActivePhase);

UE_LOGFMT(LogAngelscript, Log, "Validated session schema '{}' (resetTriggered={}).", ActiveSchema, bResetTriggered);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
