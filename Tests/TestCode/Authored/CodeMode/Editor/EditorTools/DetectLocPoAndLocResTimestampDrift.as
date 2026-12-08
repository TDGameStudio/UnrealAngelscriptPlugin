/**
 * @version v1
 * @summary Detects stale compiled .locres binaries whose timestamps or entry counts lag behind source .po translation files across localization targets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * detect-localization-po-and-locres-timestamp-drift
 */
/**
 * @begin detect-localization-po-and-locres-timestamp-drift
 * @summary Queries LocalizationAudit for per-culture PO and LocRes timestamps and entry counts to flag uncompiled translation drift.
 * @topic CodeMode
 */
TArray<FLocCultureCompileStatus> CultureStats;
LocalizationAudit::GetCultureCompileStatus("Game", CultureStats);

FJsonArray StaleCultures;
int32 TotalPoEntries = 0;

for (int32 i = 0; i < CultureStats.Num(); ++i)
{
	FLocCultureCompileStatus Stat = CultureStats[i];
	TotalPoEntries += Stat.PoEntryCount;

	bool bTimestampStale = Stat.PoLastModifiedUnix > Stat.LocResLastModifiedUnix;
	bool bCountMismatch = Stat.PoEntryCount != Stat.LocResEntryCount;
	bool bMissingLocRes = !Stat.bHasLocRes;

	if (bMissingLocRes || bTimestampStale || bCountMismatch)
	{
		FJsonObject Item;
		Item.SetStringField("culture", Stat.CultureCode);
		Item.SetBoolField("hasLocRes", Stat.bHasLocRes);
		Item.SetBoolField("timestampStale", bTimestampStale);
		Item.SetNumberField("poEntryCount", Stat.PoEntryCount);
		Item.SetNumberField("locResEntryCount", Stat.LocResEntryCount);
		StaleCultures.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetBoolField("passed", StaleCultures.Num() == 0);
Report.SetNumberField("cultureCount", CultureStats.Num());
Report.SetNumberField("totalPoEntries", TotalPoEntries);
Report.SetNumberField("staleCultureCount", StaleCultures.Num());
Report.SetArrayField("staleCultures", StaleCultures);

if (StaleCultures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} localization cultures with stale or missing .locres binaries.", StaleCultures.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Checked PO vs LocRes freshness across {} cultures: {} drifted.", CultureStats.Num(), StaleCultures.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
