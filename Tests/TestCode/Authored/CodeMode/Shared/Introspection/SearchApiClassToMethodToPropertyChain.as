/**
 * @version v1
 * @summary Runs a three-stage FAngelscriptApiSearch chain from CharacterMovement classes to methods and properties to cross-reference getters.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * search-api-class-to-method-to-property-chain
 */
/**
 * @begin search-api-class-to-method-to-property-chain
 * @summary Discovers CharacterMovement classes via FAngelscriptApiSearch, inspects bound methods and properties on the top match, and pairs getter overlap.
 * @topic CodeMode
 */
FAngelscriptApiSearchRequest ClassReq;
ClassReq.Query = "CharacterMovement";
ClassReq.Kind = EAngelscriptApiSearchKind::Class;
ClassReq.Limit = 20;
ClassReq.Offset = 0;

FAngelscriptApiSearchResult ClassRes = FAngelscriptApiSearch::Search(ClassReq);

FString SelectedOwner = "";
for (int32 Index = 0; Index < ClassRes.Entries.Num(); ++Index)
{
	if (ClassRes.Entries[Index].Name == "UCharacterMovementComponent")
	{
		SelectedOwner = ClassRes.Entries[Index].Name;
		break;
	}
}
if (SelectedOwner.IsEmpty() && ClassRes.Entries.Num() > 0)
{
	SelectedOwner = ClassRes.Entries[0].Name;
}

TMap<FString, bool> PropertyNames;
FJsonArray PropList;
FJsonArray MatchedGetters;
int32 MethodCount = 0;

if (!SelectedOwner.IsEmpty())
{
	FAngelscriptApiSearchRequest PropReq;
	PropReq.Query = "";
	PropReq.Kind = EAngelscriptApiSearchKind::Property;
	PropReq.OwnerType = SelectedOwner;
	PropReq.Limit = 60;
	FAngelscriptApiSearchResult PropRes = FAngelscriptApiSearch::Search(PropReq);

	for (int32 PIdx = 0; PIdx < PropRes.Entries.Num(); ++PIdx)
	{
		FString PropName = PropRes.Entries[PIdx].Name;
		PropertyNames.Add(PropName, true);
		if (PropList.Num() < 40)
		{
			FJsonObject PObj;
			PObj.SetStringField("name", PropName);
			PObj.SetStringField("declaration", PropRes.Entries[PIdx].Declaration);
			PropList.AddObject(PObj);
		}
	}

	FAngelscriptApiSearchRequest MethodReq;
	MethodReq.Query = "Get";
	MethodReq.Kind = EAngelscriptApiSearchKind::Method;
	MethodReq.OwnerType = SelectedOwner;
	MethodReq.Limit = 60;
	FAngelscriptApiSearchResult MethodRes = FAngelscriptApiSearch::Search(MethodReq);
	MethodCount = MethodRes.Entries.Num();

	for (int32 MIdx = 0; MIdx < MethodRes.Entries.Num(); ++MIdx)
	{
		FString MethodName = MethodRes.Entries[MIdx].Name;
		if (MethodName.StartsWith("Get") && MethodName.Len() > 3)
		{
			FString Stem = MethodName.RightChop(3);
			if (PropertyNames.Contains(Stem) && MatchedGetters.Num() < 40)
			{
				FJsonObject PairObj;
				PairObj.SetStringField("method", MethodName);
				PairObj.SetStringField("property", Stem);
				PairObj.SetStringField("declaration", MethodRes.Entries[MIdx].Declaration);
				MatchedGetters.AddObject(PairObj);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("classMatches", ClassRes.TotalMatches);
Report.SetStringField("selectedOwner", SelectedOwner);
Report.SetNumberField("propertyCount", PropertyNames.Num());
Report.SetNumberField("getterMethodCount", MethodCount);
Report.SetNumberField("pairedGetterPropertyCount", MatchedGetters.Num());
Report.SetArrayField("properties", PropList);
Report.SetArrayField("pairedGetters", MatchedGetters);

UE_LOGFMT(LogAngelscript, Log, "Progressive chain on {}: {} properties, {} getters, {} paired.", SelectedOwner, PropertyNames.Num(), MethodCount, MatchedGetters.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
