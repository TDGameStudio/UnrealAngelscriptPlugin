/**
 * @version v1
 * @summary Audits UCurveTable storage modes and FRichCurve key interpolation modes to detect unintended cubic overshoot on discrete gameplay tables.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveTables
 *
 * validate-curve-table-mode-interp-consistency
 */
/**
 * @begin validate-curve-table-mode-interp-consistency
 * @summary Classifies UCurveTable assets by SimpleCurves vs RichCurves and detects cubic interpolation overshoot beyond key min/max bounds.
 * @topic CodeMode
 */
TArray<FAssetData> CurveAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("CurveTable")), CurveAssets);

int32 SimpleTableCount = 0;
int32 RichTableCount = 0;
FJsonArray OvershootCurves;

for (int32 i = 0; i < CurveAssets.Num(); ++i)
{
	UCurveTable Table = Cast<UCurveTable>(CurveAssets[i].GetAsset());
	if (Table == nullptr)
	{
		continue;
	}

	ECurveTableMode Mode = Table.GetCurveTableMode();
	if (Mode == ECurveTableMode::SimpleCurves)
	{
		SimpleTableCount++;
		continue;
	}
	else if (Mode == ECurveTableMode::RichCurves)
	{
		RichTableCount++;
	}

	FString TablePath = Table.GetPathName();
	TMap<FName, FRealCurve> RowMap = Table.GetRowMap();
	for (auto& __Pair : RowMap)
	{
		auto RowName = __Pair.Key;
		auto CurvePtr = __Pair.Value;
		if (CurvePtr == nullptr || CurvePtr.GetNumKeys() < 2)
		{
			continue;
		}

		float32 MinVal = 0.0f;
		float32 MaxVal = 0.0f;
		float32 MinTime = 0.0f;
		float32 MaxTime = 0.0f;
		CurvePtr.GetValueRange(MinVal, MaxVal);
		CurvePtr.GetTimeRange(MinTime, MaxTime);

		if (MaxTime <= MinTime)
		{
			continue;
		}

		int32 Samples = 64;
		float32 Step = (MaxTime - MinTime) / float32(Samples);
		for (int32 s = 0; s <= Samples; ++s)
		{
			float32 SampleT = MinTime + Step * float32(s);
			float32 EvalV = CurvePtr.Eval(SampleT);
			if (EvalV < MinVal - 0.01f || EvalV > MaxVal + 0.01f)
			{
				FJsonObject Overshoot;
				Overshoot.SetStringField("curveTable", TablePath);
				Overshoot.SetStringField("rowName", RowName.ToString());
				Overshoot.SetNumberField("sampleTime", SampleT);
				Overshoot.SetNumberField("evaluatedValue", EvalV);
				Overshoot.SetNumberField("keyMin", MinVal);
				Overshoot.SetNumberField("keyMax", MaxVal);
				OvershootCurves.AddObject(Overshoot);
				break;
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("simpleCurveTables", SimpleTableCount);
Report.SetNumberField("richCurveTables", RichTableCount);
Report.SetNumberField("overshootCurveCount", OvershootCurves.Num());
Report.SetArrayField("overshootCurves", OvershootCurves);

UE_LOGFMT(LogAngelscript, Log, "CurveTable mode audit: {} Simple, {} Rich; {} rich curves overshoot key bounds.", SimpleTableCount, RichTableCount, OvershootCurves.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
