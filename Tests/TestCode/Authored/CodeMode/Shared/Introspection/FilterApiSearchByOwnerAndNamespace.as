/**
 * @version v1
 * @summary Runs owner-scoped FAngelscriptApiSearch queries on UWorld and UGameplayStatics to confirm runtime spawn, trace, and timer API availability.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * filter-api-search-by-owner-and-namespace
 */
/**
 * @begin filter-api-search-by-owner-and-namespace
 * @summary Verifies key runtime orchestration APIs on UWorld and UGameplayStatics using OwnerType-filtered FAngelscriptApiSearch requests.
 * @topic CodeMode
 */
TArray<FString> Owners;
TArray<FString> Keywords;

Owners.Add("UWorld");
Keywords.Add("Time");
Owners.Add("UWorld");
Keywords.Add("Level");
Owners.Add("UGameplayStatics");
Keywords.Add("Actor");
Owners.Add("UGameplayStatics");
Keywords.Add("Sound");

FJsonArray ProbeResults;
int32 ReadyProbeCount = 0;

for (int32 Index = 0; Index < Owners.Num(); ++Index)
{
	FAngelscriptApiSearchRequest Req;
	Req.OwnerType = Owners[Index];
	Req.Query = Keywords[Index];
	Req.Kind = EAngelscriptApiSearchKind::Method;
	Req.Limit = 25;

	FAngelscriptApiSearchResult Res = FAngelscriptApiSearch::Search(Req);
	bool bAvailable = Res.Entries.Num() > 0;
	if (bAvailable)
	{
		ReadyProbeCount += 1;
	}

	FJsonArray FirstMatches;
	for (int32 HitIdx = 0; HitIdx < Res.Entries.Num() && FirstMatches.Num() < 8; ++HitIdx)
	{
		FirstMatches.AddString(Res.Entries[HitIdx].Name);
	}

	FJsonObject Probe;
	Probe.SetStringField("owner", Owners[Index]);
	Probe.SetStringField("keyword", Keywords[Index]);
	Probe.SetBoolField("available", bAvailable);
	Probe.SetNumberField("matchCount", Res.TotalMatches);
	Probe.SetArrayField("sampleMethods", FirstMatches);
	ProbeResults.AddObject(Probe);
}

FJsonObject Report;
Report.SetNumberField("totalProbes", Owners.Num());
Report.SetNumberField("readyProbes", ReadyProbeCount);
Report.SetArrayField("probes", ProbeResults);

UE_LOGFMT(LogAngelscript, Log, "Owner-scoped API search probes: {}/{} capabilities confirmed.", ReadyProbeCount, Owners.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
