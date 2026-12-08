/**
 * @version v1
 * @summary Audits UEnvQuery options to flag generators that lack any UEnvQueryTest or omit spatial distance, pathfinding, or visibility trace tests.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQSInspect
 *
 * check-eqs-no-trace-or-distance-scoring-tests
 */
/**
 * @begin check-eqs-no-trace-or-distance-scoring-tests
 * @summary Inspects UEnvQueryOption::Tests across all EQS assets under /Game to catch options with zero tests or missing spatial distance, trace, and pathfinding evaluation.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray FlaggedOptions;
int32 ScannedQueries = 0;
int32 ZeroTestOptionCount = 0;
int32 MissingSpatialTestCount = 0;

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

		if (Option.Tests.Num() == 0)
		{
			ZeroTestOptionCount += 1;
			FJsonObject Item;
			Item.SetStringField("envQueryPath", Query.GetPathName());
			Item.SetNumberField("optionIndex", OptIdx);
			Item.SetStringField("issue", "ZeroTestsConfigured");
			FlaggedOptions.AddObject(Item);
			continue;
		}

		bool bHasDistanceOrPathOrTrace = false;
		for (int32 TIdx = 0; TIdx < Option.Tests.Num(); ++TIdx)
		{
			UEnvQueryTest Test = Option.Tests[TIdx];
			if (Test == nullptr)
			{
				continue;
			}

			if (Cast<UEnvQueryTest_Distance>(Test) != nullptr
				|| Cast<UEnvQueryTest_Trace>(Test) != nullptr
				|| Cast<UEnvQueryTest_Pathfinding>(Test) != nullptr)
			{
				bHasDistanceOrPathOrTrace = true;
				break;
			}
		}

		if (!bHasDistanceOrPathOrTrace)
		{
			MissingSpatialTestCount += 1;
			FJsonObject Item;
			Item.SetStringField("envQueryPath", Query.GetPathName());
			Item.SetNumberField("optionIndex", OptIdx);
			Item.SetNumberField("testCount", Option.Tests.Num());
			Item.SetStringField("issue", "MissingDistanceTraceOrPathfindingTest");
			FlaggedOptions.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedEnvQueries", ScannedQueries);
Report.SetNumberField("zeroTestOptionCount", ZeroTestOptionCount);
Report.SetNumberField("missingSpatialTestCount", MissingSpatialTestCount);
Report.SetArrayField("flaggedOptions", FlaggedOptions);

if (FlaggedOptions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} EQS options ({} with zero tests, {} lacking distance/trace/pathfinding tests).", FlaggedOptions.Num(), ZeroTestOptionCount, MissingSpatialTestCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UEnvQuery assets include distance, trace, or pathfinding tests on every option.", ScannedQueries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
