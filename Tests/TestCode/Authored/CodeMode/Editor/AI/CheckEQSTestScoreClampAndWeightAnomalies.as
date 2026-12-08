/**
 * @version v1
 * @summary Audits UEnvQueryTest scoring factors, clamp bounds, and normalization settings for zero-weight scores and inverted clamp ranges.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQSInspect
 *
 * check-eqs-test-score-clamp-and-weight-anomalies
 */
/**
 * @begin check-eqs-test-score-clamp-and-weight-anomalies
 * @summary Inspects ScoringFactor, ScoreClampMin, and ScoreClampMax on all scoring UEnvQueryTest instances under /Game to catch zero-weight tests and inverted min/max clamp bounds.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Anomalies;
int32 ScannedQueries = 0;
int32 ZeroWeightCount = 0;
int32 InvertedClampCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("EnvQuery"))
	{
		continue;
	}

	UEnvQuery Query = Cast<UEnvQuery>(Assets[Index].GetAsset());
	if (Query == nullptr)
	{
		continue;
	}

	ScannedQueries += 1;
	TArray<UEnvQueryOption> Options;
	EQSAudit::GetQueryOptions(Query, Options);

	for (int32 OptIdx = 0; OptIdx < Options.Num(); ++OptIdx)
	{
		UEnvQueryOption Option = Options[OptIdx];
		if (Option == nullptr)
		{
			continue;
		}

		for (int32 TIdx = 0; TIdx < Option.Tests.Num(); ++TIdx)
		{
			UEnvQueryTest Test = Option.Tests[TIdx];
			if (Test == nullptr || Test.TestPurpose == EEnvTestPurpose::Filter)
			{
				continue;
			}

			float32 Weight = EQSAudit::GetTestScoringFactorDefault(Test);
			bool bHasClamps = false;
			float32 ClampMin = 0.0f;
			float32 ClampMax = 0.0f;
			EQSAudit::GetTestScoreClampBounds(Test, bHasClamps, ClampMin, ClampMax);

			bool bZeroWeight = FMath::Abs(Weight) < 0.0001f;
			bool bInvertedClamp = bHasClamps && (ClampMin >= ClampMax);

			if (bZeroWeight || bInvertedClamp)
			{
				if (bZeroWeight)
				{
					ZeroWeightCount += 1;
				}
				if (bInvertedClamp)
				{
					InvertedClampCount += 1;
				}

				FJsonObject Item;
				Item.SetStringField("envQueryPath", Query.GetPathName());
				Item.SetNumberField("optionIndex", OptIdx);
				Item.SetNumberField("testIndex", TIdx);
				Item.SetStringField("testClass", Test.GetClass().GetName());
				Item.SetNumberField("scoringFactor", Weight);
				Item.SetNumberField("clampMin", ClampMin);
				Item.SetNumberField("clampMax", ClampMax);
				Item.SetBoolField("zeroWeight", bZeroWeight);
				Item.SetBoolField("invertedClampRange", bInvertedClamp);
				Anomalies.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedEnvQueries", ScannedQueries);
Report.SetNumberField("zeroWeightCount", ZeroWeightCount);
Report.SetNumberField("invertedClampCount", InvertedClampCount);
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} EQS scoring anomalies ({} zero-weight, {} inverted clamps) across {} queries.", Anomalies.Num(), ZeroWeightCount, InvertedClampCount, ScannedQueries);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All scoring EQS tests across {} UEnvQuery assets have non-zero weights and valid clamp ranges.", ScannedQueries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
