/**
 * @version v1
 * @summary Audits StringTable source lengths with a 1.35x localization expansion factor against HUD and tooltip character budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StringTables
 *
 * profile-string-table-length-budget-ovf-risk
 */
/**
 * @begin profile-string-table-length-budget-ovf-risk
 * @summary Evaluates StringTable entries against MaxLength metadata or HUD/Button prefix budgets using a 1.35x expansion multiplier.
 * @topic CodeMode
 */
TArray<FName> TableIds;
StringTableDebug::GetRegisteredTableIds(TableIds);

FJsonArray OverflowRisks;
int32 EvaluatedEntries = 0;
float32 ExpansionFactor = 1.35f;

for (int32 i = 0; i < TableIds.Num(); ++i)
{
	FName TableId = TableIds[i];
	TArray<FString> Keys;
	TArray<FString> Values;
	StringTableDebug::DumpTableEntries(TableId, Keys, Values);

	for (int32 e = 0; e < Keys.Num(); ++e)
	{
		FString Key = Keys[e];
		FString Text = Values[e];
		int32 Budget = 0;

		FString MetaMaxLen = StringTableDebug::GetEntryMetaData(TableId, Key, FName("MaxLength"));
		if (!MetaMaxLen.IsEmpty())
		{
			Budget = String::Conv_StringToInt(MetaMaxLen);
		}
		else if (Key.StartsWith("HUD_") || Key.StartsWith("BTN_"))
		{
			Budget = 24;
		}
		else if (Key.StartsWith("TITLE_"))
		{
			Budget = 48;
		}

		if (Budget <= 0)
		{
			continue;
		}

		EvaluatedEntries++;
		int32 ProjectedLen = FMath::CeilToInt(float32(Text.Len()) * ExpansionFactor);
		if (ProjectedLen > Budget)
		{
			FJsonObject Risk;
			Risk.SetStringField("tableId", TableId.ToString());
			Risk.SetStringField("key", Key);
			Risk.SetNumberField("sourceChars", Text.Len());
			Risk.SetNumberField("projectedLocChars", ProjectedLen);
			Risk.SetNumberField("budgetChars", Budget);
			OverflowRisks.AddObject(Risk);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedEntries", EvaluatedEntries);
Report.SetNumberField("expansionFactor", ExpansionFactor);
Report.SetNumberField("overflowRiskCount", OverflowRisks.Num());
Report.SetArrayField("overflowRisks", OverflowRisks);

UE_LOGFMT(LogAngelscript, Log, "StringTable length budget audit: {} of {} budgeted entries exceed limit after {}x localization expansion.", OverflowRisks.Num(), EvaluatedEntries, ExpansionFactor);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
