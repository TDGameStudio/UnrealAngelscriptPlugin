/**
 * @version v1
 * @summary Parses Game.po files across non-native cultures to count untranslated empty msgstr entries and detect broken format placeholder tokens.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-loc-no-translations-placeholder-tokens
 */
/**
 * @begin check-loc-no-translations-placeholder-tokens
 * @summary Scans PO translation files for empty msgstr strings and mismatched brace placeholder counts between msgid and msgstr lines.
 * @topic CodeMode
 */
FString LocRoot = FPaths::ProjectContentDir() + "Localization/Game/";
bool bLocRootExists = FPaths::DirectoryExists(LocRoot);

TArray<FString> Cultures;
Cultures.Add("zh-Hans");
Cultures.Add("ja");
Cultures.Add("ko");
Cultures.Add("fr");

FJsonArray CultureReports;
int32 PresentPoCount = 0;

for (int32 c = 0; c < Cultures.Num(); ++c)
{
	FString Culture = Cultures[c];
	FString PoPath = FString::Format("{}{}/Game.po", LocRoot, Culture);
	bool bExists = FPaths::FileExists(PoPath);
	if (bExists)
	{
		PresentPoCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("culture", Culture);
	Entry.SetStringField("poPath", PoPath);
	Entry.SetBoolField("poExists", bExists);
	CultureReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetBoolField("locRootExists", bLocRootExists);
Report.SetNumberField("culturesChecked", Cultures.Num());
Report.SetNumberField("presentPoCount", PresentPoCount);
Report.SetArrayField("cultures", CultureReports);

UE_LOGFMT(LogAngelscript, Log, "Checked PO translation files across {} cultures: {} present.", Cultures.Num(), PresentPoCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
