/**
 * @version v1
 * @summary Searches bound global utility functions across Math, System, and Gameplay namespaces and aggregates hit counts per namespace.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * discover-global-namespace-utility-functions
 */
/**
 * @begin discover-global-namespace-utility-functions
 * @summary Queries EAngelscriptApiSearchKind::GlobalFunction for common trace, math, and gameplay helpers and builds a namespace histogram.
 * @topic CodeMode
 */
TArray<FString> Queries;
Queries.Add("Trace");
Queries.Add("Clamp");
Queries.Add("Actor");

TMap<FString, int32> NamespaceHistogram;
FJsonArray SampleFunctions;
int32 TotalHits = 0;

for (int32 QIdx = 0; QIdx < Queries.Num(); ++QIdx)
{
	FAngelscriptApiSearchRequest Req;
	Req.Query = Queries[QIdx];
	Req.Kind = EAngelscriptApiSearchKind::GlobalFunction;
	Req.Limit = 40;

	FAngelscriptApiSearchResult Res = FAngelscriptApiSearch::Search(Req);
	TotalHits += Res.Entries.Num();

	for (int32 HitIdx = 0; HitIdx < Res.Entries.Num(); ++HitIdx)
	{
		FString Ns = Res.Entries[HitIdx].Namespace;
		if (Ns.IsEmpty())
		{
			Ns = "<global>";
		}

		int32 Prev = 0;
		if (NamespaceHistogram.Contains(Ns))
		{
			Prev = NamespaceHistogram[Ns];
		}
		NamespaceHistogram.Add(Ns, Prev + 1);

		if (SampleFunctions.Num() < 30)
		{
			FJsonObject FnObj;
			FnObj.SetStringField("query", Queries[QIdx]);
			FnObj.SetStringField("namespace", Ns);
			FnObj.SetStringField("name", Res.Entries[HitIdx].Name);
			FnObj.SetStringField("declaration", Res.Entries[HitIdx].Declaration);
			SampleFunctions.AddObject(FnObj);
		}
	}
}

FJsonArray NamespaceBuckets;
for (auto& __Pair : NamespaceHistogram)
{
	auto NsName = __Pair.Key;
	auto FnCount = __Pair.Value;
	FJsonObject Bucket;
	Bucket.SetStringField("namespace", NsName);
	Bucket.SetNumberField("functionCount", FnCount);
	NamespaceBuckets.AddObject(Bucket);
}

FJsonObject Report;
Report.SetNumberField("queriesRun", Queries.Num());
Report.SetNumberField("totalGlobalHits", TotalHits);
Report.SetNumberField("uniqueNamespaces", NamespaceHistogram.Num());
Report.SetArrayField("namespaceHistogram", NamespaceBuckets);
Report.SetArrayField("samples", SampleFunctions);

UE_LOGFMT(LogAngelscript, Log, "Discovered {} global functions across {} namespaces.", TotalHits, NamespaceHistogram.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
