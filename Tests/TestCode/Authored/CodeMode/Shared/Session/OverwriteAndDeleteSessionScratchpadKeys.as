/**
 * @version v1
 * @summary Exercises CodeMode session scratchpad key creation, overwrite, existence checks, and full clear lifecycle.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionIsolation
 *
 * overwrite-and-delete-session-scratchpad-keys
 */
/**
 * @begin overwrite-and-delete-session-scratchpad-keys
 * @summary Sets a session scratchpad key, overwrites its value, clears the session store, and reports each observed state transition.
 * @topic CodeMode
 */
FString KeyName = "audit.activeTarget";

CodeMode::SessionSet(KeyName, "/Game/Maps/Lobby");
bool bHasAfterInitialSet = CodeMode::SessionHas(KeyName);
FString InitialValue = CodeMode::SessionGet(KeyName);

CodeMode::SessionSet(KeyName, "/Game/Maps/CombatArena");
FString OverwrittenValue = CodeMode::SessionGet(KeyName);

CodeMode::SessionClear();
bool bHasAfterClear = CodeMode::SessionHas(KeyName);
FString ValueAfterClear = CodeMode::SessionGet(KeyName);

FJsonObject Report;
Report.SetBoolField("hasAfterInitialSet", bHasAfterInitialSet);
Report.SetStringField("initialValue", InitialValue);
Report.SetStringField("overwrittenValue", OverwrittenValue);
Report.SetBoolField("hasAfterClear", bHasAfterClear);
Report.SetBoolField("emptyAfterClear", ValueAfterClear.IsEmpty());

UE_LOGFMT(LogAngelscript, Log, "Session lifecycle check: initial={}, overwritten={}, cleared={}", InitialValue, OverwrittenValue, !bHasAfterClear);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
