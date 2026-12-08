/**
 * @version v1
 * @summary Verifies bound method overload signatures for trace and actor spawning APIs using FAngelscriptApiSearch to prevent call ambiguity.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * verify-method-overloads-before-emit
 */
/**
 * @begin verify-method-overloads-before-emit
 * @summary Searches for LineTraceSingleByChannel and GetAllActorsOfClass overloads and reports parameter signatures in structured JSON.
 * @topic CodeMode
 */
TArray<FString> TargetSymbols;
TargetSymbols.Add("LineTraceSingleByChannel");
TargetSymbols.Add("GetAllActorsOfClass");
TargetSymbols.Add("GetDependencies");

FJsonArray OverloadGroups;
int32 TotalOverloads = 0;

for (int32 SymIdx = 0; SymIdx < TargetSymbols.Num(); ++SymIdx)
{
	FString Symbol = TargetSymbols[SymIdx];
	TArray<FAngelscriptApiSearchHit> Hits;
	FAngelscriptApiSearch::SearchFunctions(Symbol, 20, Hits);

	FJsonArray DeclList;
	for (int32 HitIdx = 0; HitIdx < Hits.Num(); ++HitIdx)
	{
		if (Hits[HitIdx].SymbolName == Symbol)
		{
			DeclList.AddString(Hits[HitIdx].Declaration);
			TotalOverloads += 1;
		}
	}

	FJsonObject Group;
	Group.SetStringField("symbol", Symbol);
	Group.SetNumberField("overloadCount", DeclList.Num());
	Group.SetArrayField("declarations", DeclList);
	OverloadGroups.AddObject(Group);
}

FJsonObject Report;
Report.SetNumberField("queriedSymbols", TargetSymbols.Num());
Report.SetNumberField("matchedOverloads", TotalOverloads);
Report.SetArrayField("overloads", OverloadGroups);

UE_LOGFMT(LogAngelscript, Log, "Verified {} exact overload declarations across {} target APIs.", TotalOverloads, TargetSymbols.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
