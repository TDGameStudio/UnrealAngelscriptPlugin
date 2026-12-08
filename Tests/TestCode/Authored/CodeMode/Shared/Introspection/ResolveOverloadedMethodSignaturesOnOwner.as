/**
 * @version v1
 * @summary Groups overloaded Location and Rotation methods on USceneComponent via FAngelscriptApiSearch to inspect signature arities before codegen.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * resolve-overloaded-method-signatures-on-owner
 */
/**
 * @begin resolve-overloaded-method-signatures-on-owner
 * @summary Searches USceneComponent methods matching Location and Rotation and identifies symbols with multiple bound overload declarations.
 * @topic CodeMode
 */
TArray<FString> Terms;
Terms.Add("Location");
Terms.Add("Rotation");

TMap<FString, int32> OverloadCounts;
TArray<FString> AllNames;
TArray<FString> AllDecls;

for (int32 TIdx = 0; TIdx < Terms.Num(); ++TIdx)
{
	FAngelscriptApiSearchRequest Req;
	Req.Query = Terms[TIdx];
	Req.Kind = EAngelscriptApiSearchKind::Method;
	Req.OwnerType = "USceneComponent";
	Req.Limit = 50;

	FAngelscriptApiSearchResult Res = FAngelscriptApiSearch::Search(Req);
	for (int32 Index = 0; Index < Res.Entries.Num(); ++Index)
	{
		FString Sym = Res.Entries[Index].Name;
		int32 Count = 0;
		if (OverloadCounts.Contains(Sym))
		{
			Count = OverloadCounts[Sym];
		}
		OverloadCounts.Add(Sym, Count + 1);
		AllNames.Add(Sym);
		AllDecls.Add(Res.Entries[Index].Declaration);
	}
}

FJsonArray OverloadedSymbols;
int32 MultiOverloadCount = 0;

for (auto& __Pair : OverloadCounts)
{
	auto SymName = __Pair.Key;
	auto ArityCount = __Pair.Value;
	if (ArityCount > 1)
	{
		MultiOverloadCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("symbol", SymName);
		Entry.SetNumberField("overloadCount", ArityCount);

		FJsonArray Signatures;
		for (int32 Idx = 0; Idx < AllNames.Num(); ++Idx)
		{
			if (AllNames[Idx] == SymName && Signatures.Num() < 8)
			{
				Signatures.AddString(AllDecls[Idx]);
			}
		}
		Entry.SetArrayField("declarations", Signatures);
		OverloadedSymbols.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("ownerType", "USceneComponent");
Report.SetNumberField("totalDeclarations", AllDecls.Num());
Report.SetNumberField("uniqueMethodNames", OverloadCounts.Num());
Report.SetNumberField("overloadedSymbolCount", MultiOverloadCount);
Report.SetArrayField("overloadedSymbols", OverloadedSymbols);

UE_LOGFMT(LogAngelscript, Log, "Resolved {} USceneComponent transform declarations with {} overloaded symbols.", AllDecls.Num(), MultiOverloadCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
