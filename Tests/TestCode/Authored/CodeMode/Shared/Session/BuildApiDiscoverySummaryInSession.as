/**
 * @version v1
 * @summary Persists FAngelscriptApiSearch owner discovery results into CodeMode Session state to avoid redundant API scans across multi-turn workflows.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 * @topic Cap:SessionScratchpad
 *
 * build-api-discovery-summary-in-session
 */
/**
 * @begin build-api-discovery-summary-in-session
 * @summary Checks CodeMode::SessionHas for a cached API owner type, runs FAngelscriptApiSearch on cache miss, and drills into member declarations.
 * @topic CodeMode
 */
FString CacheKey = "api_search_cached_owner";
bool bCacheHit = CodeMode::SessionHas(CacheKey);
FString OwnerType = "";

if (bCacheHit)
{
	OwnerType = CodeMode::SessionGet(CacheKey);
}
else
{
	FAngelscriptApiSearchRequest ClassReq;
	ClassReq.Query = "NiagaraComponent";
	ClassReq.Kind = EAngelscriptApiSearchKind::Class;
	ClassReq.Limit = 10;

	FAngelscriptApiSearchResult ClassRes = FAngelscriptApiSearch::Search(ClassReq);
	if (ClassRes.Entries.Num() > 0)
	{
		OwnerType = ClassRes.Entries[0].Name;
		CodeMode::SessionSet(CacheKey, OwnerType);
	}
}

FJsonArray MemberList;
int32 TotalMembers = 0;

if (!OwnerType.IsEmpty())
{
	FAngelscriptApiSearchRequest MemberReq;
	MemberReq.OwnerType = OwnerType;
	MemberReq.Query = "Variable";
	MemberReq.Kind = EAngelscriptApiSearchKind::Method;
	MemberReq.Limit = 30;

	FAngelscriptApiSearchResult MemberRes = FAngelscriptApiSearch::Search(MemberReq);
	TotalMembers = MemberRes.TotalMatches;

	for (int32 Index = 0; Index < MemberRes.Entries.Num(); ++Index)
	{
		FJsonObject Item;
		Item.SetStringField("name", MemberRes.Entries[Index].Name);
		Item.SetStringField("declaration", MemberRes.Entries[Index].Declaration);
		MemberList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetBoolField("sessionCacheHit", bCacheHit);
Report.SetStringField("resolvedOwner", OwnerType);
Report.SetNumberField("totalMatchingMembers", TotalMembers);
Report.SetArrayField("members", MemberList);

UE_LOGFMT(LogAngelscript, Log, "Session-backed API discovery for {} (cacheHit={}, members={}).", OwnerType, bCacheHit, MemberList.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
