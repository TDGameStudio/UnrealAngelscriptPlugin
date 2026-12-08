/**
 * @version v1
 * @summary Reads filter prefix and result cap parameters from CodeMode Session to query UClass::GetAllClasses with bounded JSON output.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionScratchpad
 *
 * filter-reflection-with-session-params
 */
/**
 * @begin filter-reflection-with-session-params
 * @summary Uses session-configured query_prefix and max_results parameters to filter registered UClasses and records the match count back to session.
 * @topic CodeMode
 */
FString QueryPrefix = CodeMode::SessionHas("query_prefix") ? CodeMode::SessionGet("query_prefix") : "Angelscript";
int32 MaxResults = 25;
if (CodeMode::SessionHas("max_results"))
{
	FJsonObject MaxObj;
	MaxObj.LoadFromString("{\"v\":" + CodeMode::SessionGet("max_results") + "}");
	MaxResults = int32(MaxObj.GetNumberField("v"));
}

if (MaxResults <= 0)
{
	MaxResults = 25;
}
if (MaxResults > 100)
{
	MaxResults = 100;
}

TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

int32 TotalMatches = 0;
FJsonArray MatchedClasses;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ClsName = Cls.GetName().ToString();
	if (ClsName.Contains(QueryPrefix))
	{
		TotalMatches += 1;
		if (MatchedClasses.Num() < MaxResults)
		{
			FJsonObject Item;
			Item.SetStringField("name", ClsName);
			Item.SetStringField("path", Cls.GetPathName());
			MatchedClasses.AddObject(Item);
		}
	}
}

CodeMode::SessionSet("last_query_match_count", FString::Format("{}", TotalMatches));

FJsonObject Report;
Report.SetStringField("queryPrefix", QueryPrefix);
Report.SetNumberField("maxResults", MaxResults);
Report.SetNumberField("totalMatches", TotalMatches);
Report.SetNumberField("returnedCount", MatchedClasses.Num());
Report.SetBoolField("truncated", TotalMatches > MatchedClasses.Num());
Report.SetArrayField("matches", MatchedClasses);

UE_LOGFMT(LogAngelscript, Log, "Filtered UClasses by '{}': {} matches (returned {}).", QueryPrefix, TotalMatches, MatchedClasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
