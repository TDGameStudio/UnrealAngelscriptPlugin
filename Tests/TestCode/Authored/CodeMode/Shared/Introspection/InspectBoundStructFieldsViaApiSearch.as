/**
 * @version v1
 * @summary Audits bound struct property declarations on FHitResult, FTransform, and FVector via FAngelscriptApiSearch before emitting spatial math code.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * inspect-bound-struct-fields-via-api-search
 */
/**
 * @begin inspect-bound-struct-fields-via-api-search
 * @summary Queries EAngelscriptApiSearchKind::Property for core geometry structs and verifies expected field availability in AngelScript bindings.
 * @topic CodeMode
 */
TArray<FString> StructNames;
StructNames.Add("FHitResult");
StructNames.Add("FTransform");
StructNames.Add("FVector");

FJsonArray StructReports;
int32 TotalFieldsDiscovered = 0;

for (int32 SIdx = 0; SIdx < StructNames.Num(); ++SIdx)
{
	FString Owner = StructNames[SIdx];
	FAngelscriptApiSearchRequest Req;
	Req.Query = "";
	Req.Kind = EAngelscriptApiSearchKind::Property;
	Req.OwnerType = Owner;
	Req.Limit = 50;

	FAngelscriptApiSearchResult Res = FAngelscriptApiSearch::Search(Req);
	TotalFieldsDiscovered += Res.Entries.Num();

	FJsonArray Fields;
	for (int32 FIdx = 0; FIdx < Res.Entries.Num(); ++FIdx)
	{
		if (Fields.Num() < 25)
		{
			FJsonObject FieldObj;
			FieldObj.SetStringField("name", Res.Entries[FIdx].Name);
			FieldObj.SetStringField("declaration", Res.Entries[FIdx].Declaration);
			Fields.AddObject(FieldObj);
		}
	}

	FJsonObject StructObj;
	StructObj.SetStringField("structName", Owner);
	StructObj.SetNumberField("fieldCount", Res.Entries.Num());
	StructObj.SetNumberField("totalMatches", Res.TotalMatches);
	StructObj.SetArrayField("fields", Fields);
	StructReports.AddObject(StructObj);
}

FJsonObject Report;
Report.SetNumberField("structsAudited", StructNames.Num());
Report.SetNumberField("totalFieldsDiscovered", TotalFieldsDiscovered);
Report.SetArrayField("structs", StructReports);

UE_LOGFMT(LogAngelscript, Log, "Audited {} core structs via FAngelscriptApiSearch ({} bound fields).", StructNames.Num(), TotalFieldsDiscovered);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
