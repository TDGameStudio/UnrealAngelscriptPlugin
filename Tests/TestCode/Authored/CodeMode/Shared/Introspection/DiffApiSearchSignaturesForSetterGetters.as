/**
 * @version v1
 * @summary Compares Get and Set method pairs on UPrimitiveComponent via FAngelscriptApiSearch to classify read-only versus read-write bound APIs.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * diff-api-search-signatures-for-setter-getters
 */
/**
 * @begin diff-api-search-signatures-for-setter-getters
 * @summary Fetches Get* and Set* methods on UPrimitiveComponent and partitions property stems into read-write, read-only, and write-only sets.
 * @topic CodeMode
 */
FAngelscriptApiSearchRequest GetReq;
GetReq.Query = "Get";
GetReq.Kind = EAngelscriptApiSearchKind::Method;
GetReq.OwnerType = "UPrimitiveComponent";
GetReq.Limit = 80;
FAngelscriptApiSearchResult GetRes = FAngelscriptApiSearch::Search(GetReq);

FAngelscriptApiSearchRequest SetReq;
SetReq.Query = "Set";
SetReq.Kind = EAngelscriptApiSearchKind::Method;
SetReq.OwnerType = "UPrimitiveComponent";
SetReq.Limit = 80;
FAngelscriptApiSearchResult SetRes = FAngelscriptApiSearch::Search(SetReq);

TMap<FString, bool> GetterStems;
TMap<FString, bool> SetterStems;

for (int32 Index = 0; Index < GetRes.Entries.Num(); ++Index)
{
	FString Name = GetRes.Entries[Index].Name;
	if (Name.StartsWith("Get") && Name.Len() > 3)
	{
		GetterStems.Add(Name.RightChop(3), true);
	}
}

for (int32 Index = 0; Index < SetRes.Entries.Num(); ++Index)
{
	FString Name = SetRes.Entries[Index].Name;
	if (Name.StartsWith("Set") && Name.Len() > 3)
	{
		SetterStems.Add(Name.RightChop(3), true);
	}
}

FJsonArray ReadWriteStems;
FJsonArray ReadOnlyStems;
FJsonArray WriteOnlyStems;

for (auto& __Pair : GetterStems)
{
	auto Stem = __Pair.Key;
	auto bHasGet = __Pair.Value;
	if (SetterStems.Contains(Stem))
	{
		if (ReadWriteStems.Num() < 40)
		{
			ReadWriteStems.AddString(Stem);
		}
	}
	else if (ReadOnlyStems.Num() < 40)
	{
		ReadOnlyStems.AddString(Stem);
	}
}

for (auto& __Pair : SetterStems)
{
	auto Stem = __Pair.Key;
	auto bHasSet = __Pair.Value;
	if (!GetterStems.Contains(Stem) && WriteOnlyStems.Num() < 40)
	{
		WriteOnlyStems.AddString(Stem);
	}
}

FJsonObject Report;
Report.SetStringField("ownerType", "UPrimitiveComponent");
Report.SetNumberField("getterCount", GetterStems.Num());
Report.SetNumberField("setterCount", SetterStems.Num());
Report.SetArrayField("readWriteStems", ReadWriteStems);
Report.SetArrayField("readOnlyStems", ReadOnlyStems);
Report.SetArrayField("writeOnlyStems", WriteOnlyStems);

UE_LOGFMT(LogAngelscript, Log, "UPrimitiveComponent accessor diff: {} getters, {} setters.", GetterStems.Num(), SetterStems.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
