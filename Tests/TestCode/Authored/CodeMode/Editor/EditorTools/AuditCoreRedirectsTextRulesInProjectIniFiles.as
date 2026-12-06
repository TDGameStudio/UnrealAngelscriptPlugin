/**
 * @version v1
 * @summary Parses raw CoreRedirects sections in DefaultEngine.ini to validate rule syntax, matching parentheses, and duplicate OldName declarations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-core-redirects-text-rules-in-project-ini-files
 */
/**
 * @begin audit-core-redirects-text-rules-in-project-ini-files
 * @summary Inspects CoreRedirects lines in DefaultEngine.ini via FFileHelper to flag malformed OldName or NewName pairs and duplicate rules.
 * @topic CodeMode
 */
FString EngineIniPath = FPaths::ProjectConfigDir() + "DefaultEngine.ini";
FString IniContent;
bool bLoaded = FFileHelper::LoadFileToString(IniContent, EngineIniPath);

FJsonArray SyntaxErrors;
FJsonArray DuplicateRules;
TMap<FString, int32> SeenOldNames;
int32 TotalRedirectLines = 0;

if (bLoaded)
{
	TArray<FString> Lines;
	IniContent.ParseIntoArrayLines(Lines, true);
	bool bInCoreRedirects = false;

	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		FString Line = Lines[i].TrimStartAndEnd();
		if (Line.IsEmpty() || Line.StartsWith(";"))
		{
			continue;
		}
		if (Line.StartsWith("["))
		{
			bInCoreRedirects = (Line == "[CoreRedirects]");
			continue;
		}
		if (!bInCoreRedirects)
		{
			continue;
		}

		TotalRedirectLines += 1;
		bool bHasOld = Line.Contains("OldName=");
		bool bHasNew = Line.Contains("NewName=");
		bool bBalancedParens = Line.Contains("(") && Line.EndsWith(")");

		if (!bHasOld || !bHasNew || !bBalancedParens)
		{
			FJsonObject Err;
			Err.SetNumberField("line", i + 1);
			Err.SetStringField("text", Line);
			SyntaxErrors.AddObject(Err);
			continue;
		}

		int32 OldStart = Line.Find("OldName=") + 8;
		int32 CommaIdx = Line.Find(",", ESearchCase::IgnoreCase, ESearchDir::FromStart, OldStart);
		if (CommaIdx > OldStart)
		{
			FString OldVal = Line.Mid(OldStart, CommaIdx - OldStart).Replace("\"", "").TrimStartAndEnd();
			if (SeenOldNames.Contains(OldVal))
			{
				FJsonObject Dup;
				Dup.SetStringField("oldName", OldVal);
				Dup.SetNumberField("firstLine", SeenOldNames[OldVal]);
				Dup.SetNumberField("duplicateLine", i + 1);
				DuplicateRules.AddObject(Dup);
			}
			else
			{
				SeenOldNames.Add(OldVal, i + 1);
			}
		}
	}
}

FJsonObject Report;
Report.SetBoolField("iniLoaded", bLoaded);
Report.SetBoolField("passed", SyntaxErrors.Num() == 0 && DuplicateRules.Num() == 0);
Report.SetNumberField("totalRedirectLines", TotalRedirectLines);
Report.SetNumberField("syntaxErrorCount", SyntaxErrors.Num());
Report.SetNumberField("duplicateRuleCount", DuplicateRules.Num());
Report.SetArrayField("syntaxErrors", SyntaxErrors);
Report.SetArrayField("duplicateRules", DuplicateRules);

Log(f"Audited {TotalRedirectLines} [CoreRedirects] lines: {SyntaxErrors.Num()} syntax errors, {DuplicateRules.Num()} duplicates.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
