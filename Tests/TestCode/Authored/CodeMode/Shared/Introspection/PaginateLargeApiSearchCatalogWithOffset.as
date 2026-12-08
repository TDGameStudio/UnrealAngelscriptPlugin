/**
 * @version v1
 * @summary Paginates a large FAngelscriptApiSearch method catalog for AActor using Offset and Limit until all pages or page cap are consumed.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * paginate-large-api-search-catalog-with-offset
 */
/**
 * @begin paginate-large-api-search-catalog-with-offset
 * @summary Iterates paged FAngelscriptApiSearch::Search calls on AActor methods while tracking TotalMatches, page boundaries, and truncation flags.
 * @topic CodeMode
 */
int32 PageSize = 20;
int32 MaxPages = 8;
int32 Offset = 0;
int32 PagesFetched = 0;
int32 TotalMatches = 0;
int32 CollectedEntries = 0;
int32 TruncatedPages = 0;

FJsonArray PageSummaries;
FJsonArray SampleDeclarations;

for (int32 PageIndex = 0; PageIndex < MaxPages; ++PageIndex)
{
	FAngelscriptApiSearchRequest Req;
	Req.Query = "";
	Req.Kind = EAngelscriptApiSearchKind::Method;
	Req.OwnerType = "AActor";
	Req.Limit = PageSize;
	Req.Offset = Offset;
	Req.MaxOutputChars = 16384;

	FAngelscriptApiSearchResult Res = FAngelscriptApiSearch::Search(Req);
	PagesFetched += 1;
	TotalMatches = Res.TotalMatches;

	if (Res.bTruncated)
	{
		TruncatedPages += 1;
	}

	FJsonObject PageInfo;
	PageInfo.SetNumberField("pageIndex", PageIndex);
	PageInfo.SetNumberField("offset", Offset);
	PageInfo.SetNumberField("returnedCount", Res.Entries.Num());
	PageInfo.SetBoolField("truncated", Res.bTruncated);
	PageSummaries.AddObject(PageInfo);

	for (int32 Index = 0; Index < Res.Entries.Num(); ++Index)
	{
		CollectedEntries += 1;
		if (SampleDeclarations.Num() < 25)
		{
			SampleDeclarations.AddString(Res.Entries[Index].Declaration);
		}
	}

	Offset += Res.Entries.Num();
	if (Res.Entries.Num() < PageSize || Offset >= TotalMatches)
	{
		break;
	}
}

bool bExhaustedCatalog = (TotalMatches > 0) && (Offset >= TotalMatches);

FJsonObject Report;
Report.SetStringField("ownerType", "AActor");
Report.SetNumberField("pageSize", PageSize);
Report.SetNumberField("pagesFetched", PagesFetched);
Report.SetNumberField("totalMatches", TotalMatches);
Report.SetNumberField("collectedEntries", CollectedEntries);
Report.SetNumberField("truncatedPages", TruncatedPages);
Report.SetBoolField("exhaustedCatalog", bExhaustedCatalog);
Report.SetArrayField("pages", PageSummaries);
Report.SetArrayField("sampleDeclarations", SampleDeclarations);

UE_LOGFMT(LogAngelscript, Log, "Paginated AActor methods across {} pages ({}/{} entries, exhausted={}).", PagesFetched, CollectedEntries, TotalMatches, bExhaustedCatalog);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
