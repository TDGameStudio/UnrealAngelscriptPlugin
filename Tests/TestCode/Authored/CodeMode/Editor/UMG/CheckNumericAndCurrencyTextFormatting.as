/**
 * @version v1
 * @summary Detects hardcoded currency symbols and locale-rigid numeric punctuation inside StringTable localization strings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-numeric-and-currency-text-formatting
 */
/**
 * @begin check-numeric-and-currency-text-formatting
 * @summary Detects hardcoded currency symbols and locale-rigid numeric punctuation inside StringTable localization strings.
 * @topic CodeMode
 */
TArray<FAssetData> StringTables;
IAssetRegistry::GetAssetsByPath(FName("/Game/Localization"), StringTables, true);

FJsonArray HardcodedNumerics;
int32 EntriesScanned = 0;

for (int32 i = 0; i < StringTables.Num(); ++i)
{
	if (StringTables[i].AssetClassPath.GetAssetName() != FName("StringTable"))
	{
		continue;
	}

	FName TableId = StringTables[i].PackageName;
	TArray<FString> Keys;
	TextInspector::GetStringTableKeys(TableId, Keys);

	for (int32 k = 0; k < Keys.Num(); ++k)
	{
		FString SourceStr;
		if (!TextInspector::TryResolveStringTableEntry(TableId, Keys[k], SourceStr))
		{
			continue;
		}

		EntriesScanned++;
		bool bHasHardcodedCurrency = SourceStr.Contains("$") || SourceStr.Contains("USD") || SourceStr.Contains("EUR");
		bool bHasFixedThousands = SourceStr.Contains(",000") || SourceStr.Contains(",500");
		bool bHasPercentLiteral = SourceStr.Contains("%") && !SourceStr.Contains("{");

		if (bHasHardcodedCurrency || bHasFixedThousands || bHasPercentLiteral)
		{
			FJsonObject Issue;
			Issue.SetStringField("tableId", TableId.ToString());
			Issue.SetStringField("key", Keys[k]);
			Issue.SetStringField("sourcePreview", SourceStr.Left(64));
			Issue.SetBoolField("hardcodedCurrency", bHasHardcodedCurrency);
			Issue.SetBoolField("fixedThousandsSeparator", bHasFixedThousands);
			Issue.SetBoolField("literalPercentWithoutArg", bHasPercentLiteral);
			HardcodedNumerics.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("stringTableEntriesScanned", EntriesScanned);
Report.SetNumberField("hardcodedNumericCount", HardcodedNumerics.Num());
Report.SetArrayField("hardcodedNumerics", HardcodedNumerics);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Scanned {} StringTable entries; found {} locale-rigid currency or numeric literals.", EntriesScanned, HardcodedNumerics.Num());
/** @end */
