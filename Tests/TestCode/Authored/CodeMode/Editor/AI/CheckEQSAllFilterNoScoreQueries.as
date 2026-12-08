/**
 * @version v1
 * @summary Detects UEnvQuery options where every UEnvQueryTest uses Filter-only purpose, resulting in tied scores across all surviving candidates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQSInspect
 *
 * check-eqs-all-filter-no-score-queries
 */
/**
 * @begin check-eqs-all-filter-no-score-queries
 * @summary Inspects UEnvQueryTest::TestPurpose across all EQS options under /Game to identify all-filter queries that perform no candidate scoring.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray AllFilterOptions;
int32 ScannedQueries = 0;
int32 TotalOptionsChecked = 0;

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
		if (Option == nullptr || Option.Tests.Num() == 0)
		{
			continue;
		}

		TotalOptionsChecked += 1;
		int32 FilterOnlyCount = 0;
		int32 ScoringTestCount = 0;

		for (int32 TIdx = 0; TIdx < Option.Tests.Num(); ++TIdx)
		{
			UEnvQueryTest Test = Option.Tests[TIdx];
			if (Test == nullptr)
			{
				continue;
			}

			if (Test.TestPurpose == EEnvTestPurpose::Filter)
			{
				FilterOnlyCount += 1;
			}
			else if (Test.TestPurpose == EEnvTestPurpose::Score || Test.TestPurpose == EEnvTestPurpose::FilterAndScore)
			{
				ScoringTestCount += 1;
			}
		}

		if (FilterOnlyCount > 0 && ScoringTestCount == 0)
		{
			FJsonObject Item;
			Item.SetStringField("envQueryPath", Query.GetPathName());
			Item.SetNumberField("optionIndex", OptIdx);
			Item.SetNumberField("filterOnlyTestCount", FilterOnlyCount);
			Item.SetStringField("generatorClass", Option.Generator != nullptr ? Option.Generator.GetClass().GetName() : "Null");
			AllFilterOptions.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedEnvQueries", ScannedQueries);
Report.SetNumberField("totalOptionsChecked", TotalOptionsChecked);
Report.SetNumberField("allFilterNoScoreCount", AllFilterOptions.Num());
Report.SetArrayField("allFilterOptions", AllFilterOptions);

if (AllFilterOptions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} of {} EQS options configured as Filter-only with zero scoring tests.", AllFilterOptions.Num(), TotalOptionsChecked);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} EQS options across {} queries include at least one scoring test.", TotalOptionsChecked, ScannedQueries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
