/**
 * @version v1
 * @summary Audits UCurveTable time-domain coverage against expected gameplay level ranges and checks pre/post-infinity extrapolation modes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveTables
 *
 * validate-curve-table-domain-coverage-extrap
 */
/**
 * @begin validate-curve-table-domain-coverage-extrap
 * @summary Inspects GetTimeRange and PreInfinityExtrap/PostInfinityExtrap on UCurveTable rows to flag truncated level ranges or runaway extrapolation.
 * @topic CodeMode
 */
TArray<FAssetData> CurveAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("CurveTable")), CurveAssets);

FJsonArray ShortDomainCurves;
FJsonArray RiskyExtrapCurves;
float32 ExpectedMinLevel = 1.0f;
float32 ExpectedMaxLevel = 50.0f;
int32 InspectedCurves = 0;

for (int32 i = 0; i < CurveAssets.Num(); ++i)
{
	UCurveTable Table = Cast<UCurveTable>(CurveAssets[i].GetAsset());
	if (Table == nullptr)
	{
		continue;
	}

	FString TablePath = Table.GetPathName();
	TMap<FName, FRealCurve> RowMap = Table.GetRowMap();

	for (auto& __Pair : RowMap)
	{
		auto RowName = __Pair.Key;
		auto CurvePtr = __Pair.Value;
		if (CurvePtr == nullptr || CurvePtr.GetNumKeys() == 0)
		{
			continue;
		}

		InspectedCurves++;
		float32 MinTime = 0.0f;
		float32 MaxTime = 0.0f;
		CurvePtr.GetTimeRange(MinTime, MaxTime);

		if (MinTime > ExpectedMinLevel || MaxTime < ExpectedMaxLevel)
		{
			FJsonObject ShortItem;
			ShortItem.SetStringField("curveTable", TablePath);
			ShortItem.SetStringField("rowName", RowName.ToString());
			ShortItem.SetNumberField("minTime", MinTime);
			ShortItem.SetNumberField("maxTime", MaxTime);
			ShortDomainCurves.AddObject(ShortItem);
		}

		ERichCurveExtrapolation PreExtrap = CurvePtr.PreInfinityExtrap;
		ERichCurveExtrapolation PostExtrap = CurvePtr.PostInfinityExtrap;
		bool bUnsafeExtrap = (PreExtrap == ERichCurveExtrapolation::RCCE_Linear || PostExtrap == ERichCurveExtrapolation::RCCE_Linear || PostExtrap == ERichCurveExtrapolation::RCCE_Oscillate);
		if (bUnsafeExtrap)
		{
			FJsonObject ExtrapItem;
			ExtrapItem.SetStringField("curveTable", TablePath);
			ExtrapItem.SetStringField("rowName", RowName.ToString());
			ExtrapItem.SetNumberField("preExtrap", int32(PreExtrap));
			ExtrapItem.SetNumberField("postExtrap", int32(PostExtrap));
			RiskyExtrapCurves.AddObject(ExtrapItem);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedCurves", InspectedCurves);
Report.SetNumberField("expectedMinLevel", ExpectedMinLevel);
Report.SetNumberField("expectedMaxLevel", ExpectedMaxLevel);
Report.SetNumberField("shortDomainCount", ShortDomainCurves.Num());
Report.SetNumberField("riskyExtrapCount", RiskyExtrapCurves.Num());
Report.SetArrayField("shortDomainCurves", ShortDomainCurves);
Report.SetArrayField("riskyExtrapCurves", RiskyExtrapCurves);

UE_LOGFMT(LogAngelscript, Log, "CurveTable domain audit: {} curves checked; {} fall short of [{}, {}], {} use linear/oscillating extrapolation.", InspectedCurves, ShortDomainCurves.Num(), ExpectedMinLevel, ExpectedMaxLevel, RiskyExtrapCurves.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
