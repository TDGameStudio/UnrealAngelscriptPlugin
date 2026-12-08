/**
 * @version v1
 * @summary Enumerates registered StringTables in FStringTableRegistry to flag empty tables, blank source strings, and malformed keys.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StringTables
 *
 * check-string-table-reg-orphan-empty-entries
 */
/**
 * @begin check-string-table-reg-orphan-empty-entries
 * @summary Walks FStringTableRegistry::Get() tables and entries to detect empty source texts, whitespace-only strings, and invalid key names.
 * @topic CodeMode
 */
TArray<FName> RegisteredTableIds;
StringTableDebug::GetRegisteredTableIds(RegisteredTableIds);

FJsonArray EmptyTables;
FJsonArray BlankEntries;
FJsonArray BadKeyEntries;
int32 TotalEntries = 0;

for (int32 i = 0; i < RegisteredTableIds.Num(); ++i)
{
	FName TableId = RegisteredTableIds[i];
	TArray<FString> Keys;
	TArray<FString> SourceStrings;
	StringTableDebug::DumpTableEntries(TableId, Keys, SourceStrings);

	if (Keys.Num() == 0)
	{
		EmptyTables.AddString(TableId.ToString());
		continue;
	}

	for (int32 e = 0; e < Keys.Num(); ++e)
	{
		TotalEntries++;
		FString Key = Keys[e];
		FString Text = SourceStrings[e];

		if (Text.TrimStartAndEnd().IsEmpty())
		{
			FJsonObject Blank;
			Blank.SetStringField("tableId", TableId.ToString());
			Blank.SetStringField("key", Key);
			BlankEntries.AddObject(Blank);
		}

		if (Key != Key.TrimStartAndEnd() || Key.Contains(" "))
		{
			FJsonObject BadKey;
			BadKey.SetStringField("tableId", TableId.ToString());
			BadKey.SetStringField("key", Key);
			BadKeyEntries.AddObject(BadKey);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("registeredTableCount", RegisteredTableIds.Num());
Report.SetNumberField("totalEntries", TotalEntries);
Report.SetNumberField("emptyTableCount", EmptyTables.Num());
Report.SetNumberField("blankEntryCount", BlankEntries.Num());
Report.SetNumberField("badKeyCount", BadKeyEntries.Num());
Report.SetArrayField("emptyTables", EmptyTables);
Report.SetArrayField("blankEntries", BlankEntries);
Report.SetArrayField("badKeys", BadKeyEntries);

UE_LOGFMT(LogAngelscript, Log, "StringTable registry audit: {} tables ({} entries); {} empty tables, {} blank strings, {} malformed keys.", RegisteredTableIds.Num(), TotalEntries, EmptyTables.Num(), BlankEntries.Num(), BadKeyEntries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
