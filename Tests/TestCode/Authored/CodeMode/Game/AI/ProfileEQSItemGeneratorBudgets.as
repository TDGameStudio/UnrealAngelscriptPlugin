/**
 * @version v1
 * @summary Audits EQS item-generator budgets in UEnvQueryManager to flag queries generating excessive candidate items.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQS
 *
 * profile-eqs-item-generator-budgets
 */
/**
 * @begin profile-eqs-item-generator-budgets
 * @summary Inspects recent EQS query execution logs for generator item counts exceeding candidate budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for EQS item generator budget audit.");
}

UEnvQueryManager EQSManager = EQSDebug::GetQueryManager(World);
if (EQSManager == nullptr)
{
	Throw("UEnvQueryManager is not active in the current world.");
}

TArray<FEQSGeneratorBudgetSample> Samples;
EQSDebug::GetRecentGeneratorSamples(EQSManager, Samples);

const int32 MaxGeneratedItems = 256;
int32 PeakItemCount = 0;
FJsonArray OverBudgetGenerators;

for (int32 Index = 0; Index < Samples.Num(); ++Index)
{
	FEQSGeneratorBudgetSample Sample = Samples[Index];
	if (Sample.GeneratedItemCount > PeakItemCount)
	{
		PeakItemCount = Sample.GeneratedItemCount;
	}

	if (Sample.GeneratedItemCount > MaxGeneratedItems)
	{
		FJsonObject Item;
		Item.SetStringField("queryTemplate", Sample.QueryTemplateName);
		Item.SetStringField("generatorClass", Sample.GeneratorClassName);
		Item.SetNumberField("generatedItems", Sample.GeneratedItemCount);
		Item.SetNumberField("survivingItems", Sample.SurvivingItemCount);
		Item.SetNumberField("generationMs", Sample.GenerationDurationMs);
		OverBudgetGenerators.AddObject(Item);
		Warning(f"EQS generator {Sample.GeneratorClassName} in {Sample.QueryTemplateName} produced {Sample.GeneratedItemCount} items.");
	}
}

FJsonObject Report;
Report.SetNumberField("sampledQueries", Samples.Num());
Report.SetNumberField("peakGeneratedItems", PeakItemCount);
Report.SetNumberField("overBudgetCount", OverBudgetGenerators.Num());
Report.SetArrayField("overBudgetGenerators", OverBudgetGenerators);

Log(f"EQS generator budget audit: peak={PeakItemCount} items, {OverBudgetGenerators.Num()}/{Samples.Num()} exceeded {MaxGeneratedItems}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
