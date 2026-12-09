/**
 * @summary Queries bound global functions across AssetRegistry and AssetTools namespaces via FAngelscriptApiSearch before authoring asset scripts.
 * @topic CodeMode, GameHost, Shared, Introspection, CodeModeBind, Status:PendingBind, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ApiSearch
 */

/**
 * @begin search-global-asset-workflow-apis
 * @summary Enumerates callable global functions in AssetRegistry and EditorAsset namespaces to verify exact bound signatures.
 * @topic CodeMode
 */
TArray<FString> TargetNamespaces;
TargetNamespaces.Add("AssetRegistry");
TargetNamespaces.Add("CodeMode");
TargetNamespaces.Add("System");

FJsonArray NamespaceSummaries;
int32 TotalFunctionsFound = 0;

for (int32 NsIdx = 0; NsIdx < TargetNamespaces.Num(); ++NsIdx)
{
	FString NsName = TargetNamespaces[NsIdx];
	TArray<FAngelscriptApiSearchHit> FuncHits;
	FAngelscriptApiSearch::SearchNamespaceFunctions(NsName, "", 40, FuncHits);

	TotalFunctionsFound += FuncHits.Num();
	FJsonArray SampleDecls;
	for (int32 HitIdx = 0; HitIdx < FuncHits.Num() && HitIdx < 12; ++HitIdx)
	{
		SampleDecls.AddString(FuncHits[HitIdx].Declaration);
	}

	FJsonObject NsObj;
	NsObj.SetStringField("namespace", NsName);
	NsObj.SetNumberField("functionCount", FuncHits.Num());
	NsObj.SetArrayField("sampleDeclarations", SampleDecls);
	NamespaceSummaries.AddObject(NsObj);
}

FJsonObject Report;
Report.SetNumberField("namespacesQueried", TargetNamespaces.Num());
Report.SetNumberField("totalFunctionsFound", TotalFunctionsFound);
Report.SetArrayField("namespaces", NamespaceSummaries);

UE_LOGFMT(LogAngelscript, Log, "Discovered {} global functions across {} namespaces.", TotalFunctionsFound, TargetNamespaces.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
