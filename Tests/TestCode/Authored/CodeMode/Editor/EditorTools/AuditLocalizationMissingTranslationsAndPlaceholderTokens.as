/**
 * @version v1
 * @summary Parses Game.po files across non-native cultures to count untranslated empty msgstr entries and detect broken format placeholder tokens.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-localization-missing-translations-and-placeholder-tokens
 */
/**
 * @begin audit-localization-missing-translations-and-placeholder-tokens
 * @summary Scans PO translation files for empty msgstr strings and mismatched brace placeholder counts between msgid and msgstr lines.
 * @topic CodeMode
 */
FString LocRoot = FPaths::ProjectContentDir() + "Localization/Game/";

TArray<FString> Cultures;
Cultures.Add("zh-Hans");
Cultures.Add("ja");
Cultures.Add("ko");
Cultures.Add("fr");

FJsonArray CultureReports;
int32 TotalMissing = 0;
int32 TotalTokenMismatches = 0;

for (int32 c = 0; c < Cultures.Num(); ++c)
{
	FString Culture = Cultures[c];
	FString PoText;
	if (!FFileHelper::LoadFileToString(PoText, f"{LocRoot}{Culture}/Game.po"))
	{
		continue;
	}

	TArray<FString> Lines;
	PoText.ParseIntoArrayLines(Lines, true);

	FString LastMsgId = "";
	int32 Entries = 0;
	int32 Missing = 0;
	int32 Mismatches = 0;

	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		FString Line = Lines[i].TrimStartAndEnd();
		if (Line.StartsWith("msgid \""))
		{
			LastMsgId = Line.RightChop(7);
			if (LastMsgId.EndsWith("\""))
			{
				LastMsgId = LastMsgId.LeftChop(1);
			}
		}
		else if (Line.StartsWith("msgstr \"") && !LastMsgId.IsEmpty())
		{
			Entries += 1;
			FString MsgStr = Line.RightChop(8);
			if (MsgStr.EndsWith("\""))
			{
				MsgStr = MsgStr.LeftChop(1);
			}

			if (MsgStr.IsEmpty())
			{
				Missing += 1;
			}
			else
			{
				bool bIdHasToken = LastMsgId.Contains("{") && LastMsgId.Contains("}");
				bool bStrHasToken = MsgStr.Contains("{") && MsgStr.Contains("}");
				if (bIdHasToken != bStrHasToken)
				{
					Mismatches += 1;
				}
			}
			LastMsgId = "";
		}
	}

	TotalMissing += Missing;
	TotalTokenMismatches += Mismatches;

	FJsonObject Entry;
	Entry.SetStringField("culture", Culture);
	Entry.SetNumberField("entryCount", Entries);
	Entry.SetNumberField("missingTranslations", Missing);
	Entry.SetNumberField("placeholderMismatches", Mismatches);
	CultureReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetBoolField("passed", TotalMissing == 0 && TotalTokenMismatches == 0);
Report.SetNumberField("totalMissingTranslations", TotalMissing);
Report.SetNumberField("totalPlaceholderMismatches", TotalTokenMismatches);
Report.SetArrayField("cultures", CultureReports);

Log(f"Audited PO translation completeness across {CultureReports.Num()} cultures: {TotalMissing} missing, {TotalTokenMismatches} token mismatches.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
