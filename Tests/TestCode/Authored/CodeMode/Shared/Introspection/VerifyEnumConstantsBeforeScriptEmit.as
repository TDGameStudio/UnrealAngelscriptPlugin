/**
 * @version v1
 * @summary Verifies bound ECollisionChannel and ECollisionEnabled enumerator symbols via FAngelscriptApiSearch before emitting trace scripts.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ApiSearch
 *
 * verify-enum-constants-before-script-emit
 */
/**
 * @begin verify-enum-constants-before-script-emit
 * @summary Queries EAngelscriptApiSearchKind::Enum for collision enums and validates that required enumerator declarations are registered.
 * @topic CodeMode
 */
TArray<FString> TargetEnums;
TargetEnums.Add("ECollisionChannel");
TargetEnums.Add("ECollisionEnabled");
TargetEnums.Add("ETraceTypeQuery");

FJsonArray EnumReports;
int32 FoundEnumCount = 0;
int32 MissingEnumCount = 0;

for (int32 Index = 0; Index < TargetEnums.Num(); ++Index)
{
	FString EnumName = TargetEnums[Index];
	FAngelscriptApiSearchRequest Req;
	Req.Query = EnumName;
	Req.Kind = EAngelscriptApiSearchKind::Enum;
	Req.Limit = 25;

	FAngelscriptApiSearchResult Res = FAngelscriptApiSearch::Search(Req);
	bool bExactFound = false;
	FJsonArray MatchedDecls;

	for (int32 HitIdx = 0; HitIdx < Res.Entries.Num(); ++HitIdx)
	{
		if (Res.Entries[HitIdx].Name == EnumName || Res.Entries[HitIdx].Owner == EnumName)
		{
			bExactFound = true;
			if (MatchedDecls.Num() < 20)
			{
				MatchedDecls.AddString(Res.Entries[HitIdx].Declaration);
			}
		}
	}

	if (bExactFound)
	{
		FoundEnumCount += 1;
	}
	else
	{
		MissingEnumCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Expected collision enum {} was not found in bound AngelScript API.", EnumName);
	}

	FJsonObject Entry;
	Entry.SetStringField("enumName", EnumName);
	Entry.SetBoolField("bound", bExactFound);
	Entry.SetNumberField("totalHits", Res.TotalMatches);
	Entry.SetArrayField("declarations", MatchedDecls);
	EnumReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("checkedEnums", TargetEnums.Num());
Report.SetNumberField("foundEnums", FoundEnumCount);
Report.SetNumberField("missingEnums", MissingEnumCount);
Report.SetArrayField("enums", EnumReports);

UE_LOGFMT(LogAngelscript, Log, "Verified {}/{} collision enums via FAngelscriptApiSearch.", FoundEnumCount, TargetEnums.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
