/**
 * @summary Isolates multi-phase workflow state inside a shared CodeMode session using strict namespace key prefixes.
 * @topic CodeMode, GameHost, Shared, Session, CodeModeBind, Status:SupportedNow, Fixture:SharedOnly, Access:Mutate, ExpectedOutcome:ExecPassed, Cap:SessionIsolation
 */

/**
 * @begin isolate-namespaced-session-keys-across-phases
 * @summary Writes distinct cursor and digest values under two workflow prefixes and verifies zero cross-namespace leakage.
 * @topic CodeMode
 */
FString LightingCursorKey = "lightingAudit::cursor";
FString LightingDigestKey = "lightingAudit::digest";
FString FoliageCursorKey = "foliageAudit::cursor";
FString FoliageDigestKey = "foliageAudit::digest";

CodeMode::SessionSet(LightingCursorKey, "120");
CodeMode::SessionSet(LightingDigestKey, "lights-ok-120");
CodeMode::SessionSet(FoliageCursorKey, "4500");
CodeMode::SessionSet(FoliageDigestKey, "foliage-warn-4500");

FString ReadLightingCursor = CodeMode::SessionGet(LightingCursorKey);
FString ReadFoliageCursor = CodeMode::SessionGet(FoliageCursorKey);
bool bIsolated = (ReadLightingCursor != ReadFoliageCursor)
	&& CodeMode::SessionHas(LightingDigestKey)
	&& CodeMode::SessionHas(FoliageDigestKey);

FJsonObject Report;
Report.SetStringField("lightingCursor", ReadLightingCursor);
Report.SetStringField("foliageCursor", ReadFoliageCursor);
Report.SetStringField("lightingDigest", CodeMode::SessionGet(LightingDigestKey));
Report.SetStringField("foliageDigest", CodeMode::SessionGet(FoliageDigestKey));
Report.SetBoolField("namespacesIsolated", bIsolated);

UE_LOGFMT(LogAngelscript, Log, "Namespaced session isolation verified: lighting={}, foliage={}", ReadLightingCursor, ReadFoliageCursor);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
