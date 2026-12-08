/**
 * @version v1
 * @summary Compares tight versus wide MaxOutputChars budgets in FAngelscriptApiSearch to verify deterministic text truncation behavior.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * check-api-search-output-char-budget-truncation
 */
/**
 * @begin check-api-search-output-char-budget-truncation
 * @summary Runs identical AActor method searches with 2048-char and 16384-char output budgets and compares formatted text lengths and truncation flags.
 * @topic CodeMode
 */
FAngelscriptApiSearchRequest TightReq;
TightReq.Query = "Actor";
TightReq.Kind = EAngelscriptApiSearchKind::Method;
TightReq.OwnerType = "AActor";
TightReq.Limit = 60;
TightReq.MaxOutputChars = 2048;

FAngelscriptApiSearchResult TightRes = FAngelscriptApiSearch::Search(TightReq);
FString TightText = FAngelscriptApiSearch::FormatResultText(TightRes);

FAngelscriptApiSearchRequest WideReq;
WideReq.Query = "Actor";
WideReq.Kind = EAngelscriptApiSearchKind::Method;
WideReq.OwnerType = "AActor";
WideReq.Limit = 60;
WideReq.MaxOutputChars = 16384;

FAngelscriptApiSearchResult WideRes = FAngelscriptApiSearch::Search(WideReq);
FString WideText = FAngelscriptApiSearch::FormatResultText(WideRes);

bool bTightRespectsBudget = TightText.Len() <= 2048;
bool bWideReturnedMoreOrEqual = WideRes.Entries.Num() >= TightRes.Entries.Num();

FJsonObject Report;
Report.SetNumberField("tightEntryCount", TightRes.Entries.Num());
Report.SetNumberField("tightTextLen", TightText.Len());
Report.SetBoolField("tightTruncated", TightRes.bTruncated);
Report.SetBoolField("tightWithinBudget", bTightRespectsBudget);
Report.SetNumberField("wideEntryCount", WideRes.Entries.Num());
Report.SetNumberField("wideTextLen", WideText.Len());
Report.SetBoolField("wideTruncated", WideRes.bTruncated);
Report.SetBoolField("monotonicExpansion", bWideReturnedMoreOrEqual);

UE_LOGFMT(LogAngelscript, Log, "API search char-budget probe: tight={} chars ({} hits), wide={} chars ({} hits).", TightText.Len(), TightRes.Entries.Num(), WideText.Len(), WideRes.Entries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
