/**
 * @version v1
 * @summary Audits UEnvQuery test execution order to detect expensive visibility traces or pathfinding tests placed ahead of cheap distance or dot-product filters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQSInspect
 *
 * check-eqs-trace-before-filter-order
 */
/**
 * @begin check-eqs-trace-before-filter-order
 * @summary Inspects UEnvQueryOption::Tests ordering across all /Game EQS assets and flags options where Trace or Pathfinding tests execute before cheap Distance, Dot, or GameplayTags filter tests.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray MisorderedOptions;
int32 ScannedQueries = 0;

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
		if (Option == nullptr || Option.Tests.Num() < 2)
		{
			continue;
		}

		int32 FirstExpensiveIndex = -1;
		FString FirstExpensiveClass = "";
		int32 LaterCheapFilterIndex = -1;
		FString LaterCheapFilterClass = "";

		for (int32 TIdx = 0; TIdx < Option.Tests.Num(); ++TIdx)
		{
			UEnvQueryTest Test = Option.Tests[TIdx];
			if (Test == nullptr)
			{
				continue;
			}

			bool bExpensive = (Cast<UEnvQueryTest_Trace>(Test) != nullptr)
				|| (Cast<UEnvQueryTest_Pathfinding>(Test) != nullptr)
				|| (Cast<UEnvQueryTest_Overlap>(Test) != nullptr);

			bool bCheapFilter = (Test.TestPurpose == EEnvTestPurpose::Filter || Test.TestPurpose == EEnvTestPurpose::FilterAndScore)
				&& ((Cast<UEnvQueryTest_Distance>(Test) != nullptr)
					|| (Cast<UEnvQueryTest_Dot>(Test) != nullptr)
					|| (Cast<UEnvQueryTest_GameplayTags>(Test) != nullptr));

			if (bExpensive && FirstExpensiveIndex == -1)
			{
				FirstExpensiveIndex = TIdx;
				FirstExpensiveClass = Test.GetClass().GetName();
			}
			else if (bCheapFilter && FirstExpensiveIndex != -1 && LaterCheapFilterIndex == -1)
			{
				LaterCheapFilterIndex = TIdx;
				LaterCheapFilterClass = Test.GetClass().GetName();
			}
		}

		if (FirstExpensiveIndex != -1 && LaterCheapFilterIndex != -1)
		{
			FJsonObject Item;
			Item.SetStringField("envQueryPath", Query.GetPathName());
			Item.SetNumberField("optionIndex", OptIdx);
			Item.SetNumberField("expensiveTestIndex", FirstExpensiveIndex);
			Item.SetStringField("expensiveTestClass", FirstExpensiveClass);
			Item.SetNumberField("cheapFilterIndex", LaterCheapFilterIndex);
			Item.SetStringField("cheapFilterClass", LaterCheapFilterClass);
			MisorderedOptions.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedEnvQueries", ScannedQueries);
Report.SetNumberField("misorderedOptionCount", MisorderedOptions.Num());
Report.SetArrayField("misorderedOptions", MisorderedOptions);

if (MisorderedOptions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} EQS options running expensive Trace/Pathfinding tests before cheap Distance/Dot/Tag filters.", MisorderedOptions.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UEnvQuery assets order cheap filters before expensive trace or pathfinding tests.", ScannedQueries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
