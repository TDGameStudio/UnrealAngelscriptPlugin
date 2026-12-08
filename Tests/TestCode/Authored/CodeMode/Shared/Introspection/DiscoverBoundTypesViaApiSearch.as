/**
 * @version v1
 * @summary Performs progressive API discovery with FAngelscriptApiSearch by querying StaticMesh types and drilling into their bound methods.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * discover-bound-types-via-api-search
 */
/**
 * @begin discover-bound-types-via-api-search
 * @summary Runs a two-stage FAngelscriptApiSearch lookup to locate StaticMesh-related bound classes and inspect callable methods on the top match.
 * @topic CodeMode
 */
TArray<FAngelscriptApiSearchHit> TypeHits;
FAngelscriptApiSearch::SearchTypes("StaticMesh", 25, TypeHits);

FJsonArray DiscoveredTypes;
FString PrimaryTypeName = "";

for (int32 Index = 0; Index < TypeHits.Num(); ++Index)
{
	FJsonObject Entry;
	Entry.SetStringField("typeName", TypeHits[Index].SymbolName);
	Entry.SetStringField("kind", TypeHits[Index].SymbolKind);
	Entry.SetStringField("namespace", TypeHits[Index].NamespaceName);
	DiscoveredTypes.AddObject(Entry);

	if (PrimaryTypeName.IsEmpty() && TypeHits[Index].SymbolName == "UStaticMesh")
	{
		PrimaryTypeName = TypeHits[Index].SymbolName;
	}
}

if (PrimaryTypeName.IsEmpty() && TypeHits.Num() > 0)
{
	PrimaryTypeName = TypeHits[0].SymbolName;
}

FJsonArray MemberSignatures;
if (!PrimaryTypeName.IsEmpty())
{
	TArray<FAngelscriptApiSearchHit> MemberHits;
	FAngelscriptApiSearch::SearchTypeMembers(PrimaryTypeName, "LOD", 30, MemberHits);
	for (int32 MemberIdx = 0; MemberIdx < MemberHits.Num(); ++MemberIdx)
	{
		FJsonObject Sig;
		Sig.SetStringField("memberName", MemberHits[MemberIdx].SymbolName);
		Sig.SetStringField("declaration", MemberHits[MemberIdx].Declaration);
		MemberSignatures.AddObject(Sig);
	}
}

FJsonObject Report;
Report.SetNumberField("typeHitCount", TypeHits.Num());
Report.SetStringField("drilledType", PrimaryTypeName);
Report.SetNumberField("memberHitCount", MemberSignatures.Num());
Report.SetArrayField("types", DiscoveredTypes);
Report.SetArrayField("lodMembers", MemberSignatures);

UE_LOGFMT(LogAngelscript, Log, "Progressive API search found {} StaticMesh types and {} LOD members on {}.", TypeHits.Num(), MemberSignatures.Num(), PrimaryTypeName);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
