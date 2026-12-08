/**
 * @version v1
 * @summary Searches console variable help text descriptions across rendering, physics, and effects subsystems using case-insensitive keywords.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * search-cvar-help-text-by-keyword
 */
/**
 * @begin search-cvar-help-text-by-keyword
 * @summary Enumerates IConsoleManager entries and filters CVar help text for diagnostic keywords such as latency, budget, and memory.
 * @topic CodeMode
 */
TArray<FString> DomainPrefixes;
DomainPrefixes.Add("r.");
DomainPrefixes.Add("p.");
DomainPrefixes.Add("fx.");

TArray<FString> Keywords;
Keywords.Add("memory");
Keywords.Add("budget");
Keywords.Add("latency");
Keywords.Add("cull");

FJsonArray Matches;
int32 TotalScanned = 0;
int32 TotalHits = 0;
int32 MaxRecordedHits = 40;

for (int32 PrefixIdx = 0; PrefixIdx < DomainPrefixes.Num(); ++PrefixIdx)
{
	TArray<FConsoleVariableInfo> DomainVars;
	Console::ListCVars(DomainPrefixes[PrefixIdx], DomainVars);
	TotalScanned += DomainVars.Num();

	for (int32 VarIdx = 0; VarIdx < DomainVars.Num(); ++VarIdx)
	{
		FConsoleVariableInfo Info = DomainVars[VarIdx];
		FString LowerHelp = Info.HelpText.ToLower();
		FString MatchedKeyword = "";

		for (int32 KwIdx = 0; KwIdx < Keywords.Num(); ++KwIdx)
		{
			if (LowerHelp.Contains(Keywords[KwIdx]))
			{
				MatchedKeyword = Keywords[KwIdx];
				break;
			}
		}

		if (MatchedKeyword.IsEmpty())
		{
			continue;
		}

		TotalHits += 1;
		if (Matches.Num() < MaxRecordedHits)
		{
			FJsonObject Item;
			Item.SetStringField("name", Info.Name);
			Item.SetStringField("keyword", MatchedKeyword);
			Item.SetStringField("value", Info.StringValue);
			Item.SetStringField("helpExcerpt", Info.HelpText.Left(160));
			Matches.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCount", TotalScanned);
Report.SetNumberField("hitCount", TotalHits);
Report.SetNumberField("recordedCount", Matches.Num());
Report.SetArrayField("matches", Matches);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} CVars across r./p./fx. help strings and found {} keyword matches.", TotalScanned, TotalHits);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
