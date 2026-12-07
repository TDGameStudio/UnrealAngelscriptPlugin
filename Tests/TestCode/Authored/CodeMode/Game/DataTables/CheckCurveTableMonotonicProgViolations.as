/**
 * @version v1
 * @summary Evaluates progression CurveTable rows across their time domain to flag non-monotonic dips on XP, health, and damage scaling curves.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveTables
 *
 * check-curve-table-monotonic-prog-violations
 */
/**
 * @begin check-curve-table-monotonic-prog-violations
 * @summary Samples progression-named UCurveTable rows at uniform intervals to detect unintended downward dips or negative slope reversals.
 * @topic CodeMode
 */
TArray<FAssetData> CurveAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"CurveTable"), CurveAssets);

FJsonArray Violations;
int32 EvaluatedCurves = 0;
int32 SampleSteps = 50;

for (int32 i = 0; i < CurveAssets.Num(); ++i)
{
	UCurveTable Table = Cast<UCurveTable>(CurveAssets[i].GetAsset());
	if (Table == nullptr)
	{
		continue;
	}

	FString TablePath = Table.GetPathName();
	TMap<FName, FRealCurve> RowMap = Table.GetRowMap();

	for (auto RowName, auto CurvePtr : RowMap)
	{
		if (CurvePtr == nullptr || CurvePtr.GetNumKeys() < 2)
		{
			continue;
		}

		FString LowerRow = RowName.ToString().ToLower();
		bool bExpectMonotonicUp = LowerRow.Contains("xp") || LowerRow.Contains("health") || LowerRow.Contains("maxhp") || LowerRow.Contains("damage") || LowerRow.Contains("level");
		if (!bExpectMonotonicUp)
		{
			continue;
		}

		EvaluatedCurves++;
		float32 MinTime = 0.0f;
		float32 MaxTime = 0.0f;
		CurvePtr.GetTimeRange(MinTime, MaxTime);
		if (MaxTime <= MinTime)
		{
			continue;
		}

		float32 Step = (MaxTime - MinTime) / float32(SampleSteps);
		float32 PrevVal = CurvePtr.Eval(MinTime);
		for (int32 s = 1; s <= SampleSteps; ++s)
		{
			float32 SampleT = MinTime + Step * float32(s);
			float32 CurVal = CurvePtr.Eval(SampleT);
			if (CurVal + 0.001f < PrevVal)
			{
				FJsonObject Dip;
				Dip.SetStringField("curveTable", TablePath);
				Dip.SetStringField("rowName", RowName.ToString());
				Dip.SetNumberField("dipAtTime", SampleT);
				Dip.SetNumberField("previousValue", PrevVal);
				Dip.SetNumberField("currentValue", CurVal);
				Violations.AddObject(Dip);
				break;
			}
			PrevVal = CurVal;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedProgressionCurves", EvaluatedCurves);
Report.SetNumberField("monotonicViolationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	Warning(f"CurveTable monotonic audit found {Violations.Num()} progression dips across {EvaluatedCurves} curves.");
}
else
{
	Log(f"CurveTable monotonic audit passed for {EvaluatedCurves} progression curves.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
