/**
 * @version v1
 * @summary Enumerates bound UE enum symbols and numeric values via FAngelscriptApiSearch for schema-safe query construction.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * inspect-enum-values-and-flags-via-api-search
 */
/**
 * @begin inspect-enum-values-and-flags-via-api-search
 * @summary Queries EWorldType, ENetMode, and ECollisionChannel enumerators from AngelScript bindings and emits a structured symbol table.
 * @topic CodeMode
 */
TArray<FString> EnumNames;
EnumNames.Add("EWorldType");
EnumNames.Add("ENetMode");
EnumNames.Add("ECollisionChannel");

FJsonArray EnumCatalog;
int32 TotalValues = 0;

for (int32 EnumIdx = 0; EnumIdx < EnumNames.Num(); ++EnumIdx)
{
	FString EnumName = EnumNames[EnumIdx];
	TArray<FAngelscriptApiSearchHit> ValueHits;
	FAngelscriptApiSearch::SearchEnumValues(EnumName, 64, ValueHits);

	FJsonArray ValuesArray;
	for (int32 ValIdx = 0; ValIdx < ValueHits.Num(); ++ValIdx)
	{
		FJsonObject ValObj;
		ValObj.SetStringField("name", ValueHits[ValIdx].SymbolName);
		ValObj.SetStringField("declaration", ValueHits[ValIdx].Declaration);
		ValuesArray.AddObject(ValObj);
		TotalValues += 1;
	}

	FJsonObject EnumObj;
	EnumObj.SetStringField("enumName", EnumName);
	EnumObj.SetNumberField("valueCount", ValueHits.Num());
	EnumObj.SetArrayField("values", ValuesArray);
	EnumCatalog.AddObject(EnumObj);
}

FJsonObject Report;
Report.SetNumberField("enumsInspected", EnumNames.Num());
Report.SetNumberField("totalEnumValues", TotalValues);
Report.SetArrayField("catalog", EnumCatalog);

UE_LOGFMT(LogAngelscript, Log, "Enumerated {} enum values across {} engine enums.", TotalValues, EnumNames.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
