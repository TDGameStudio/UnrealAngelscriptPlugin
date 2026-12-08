/**
 * @version v1
 * @summary Estimates candidate item counts for SimpleGrid, PathingGrid, and OnCircle EQS generators and flags excessive point-density budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQSInspect
 *
 * check-eqs-excessive-grid-point-density
 */
/**
 * @begin check-eqs-excessive-grid-point-density
 * @summary Inspects grid size, spacing, and ring point counts on UEnvQuery generators under /Game to flag EQS queries that generate more than 400 candidate items per run.
 * @topic CodeMode
 */
int32 MaxEstimatedItemsPerOption = 400;
float32 MinAllowedGridSpacingCm = 40.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray OverBudgetOptions;
int32 ScannedQueries = 0;
int32 PeakEstimatedItems = 0;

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
		if (Option == nullptr || Option.Generator == nullptr)
		{
			continue;
		}

		int32 EstimatedItems = 0;
		float32 SpaceBetweenCm = 0.0f;
		float32 GridHalfExtentCm = 0.0f;
		if (!EQSAudit::EstimateGeneratorItemCount(Option.Generator, EstimatedItems, SpaceBetweenCm, GridHalfExtentCm))
		{
			continue;
		}

		if (EstimatedItems > PeakEstimatedItems)
		{
			PeakEstimatedItems = EstimatedItems;
		}

		bool bTooManyItems = EstimatedItems > MaxEstimatedItemsPerOption;
		bool bTooDenseSpacing = (SpaceBetweenCm > 0.0f) && (SpaceBetweenCm < MinAllowedGridSpacingCm);

		if (bTooManyItems || bTooDenseSpacing)
		{
			FJsonObject Item;
			Item.SetStringField("envQueryPath", Query.GetPathName());
			Item.SetNumberField("optionIndex", OptIdx);
			Item.SetStringField("generatorClass", Option.Generator.GetClass().GetName());
			Item.SetNumberField("estimatedItemCount", EstimatedItems);
			Item.SetNumberField("spaceBetweenCm", SpaceBetweenCm);
			Item.SetNumberField("gridHalfExtentCm", GridHalfExtentCm);
			Item.SetBoolField("exceedsItemBudget", bTooManyItems);
			Item.SetBoolField("belowMinSpacing", bTooDenseSpacing);
			OverBudgetOptions.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedEnvQueries", ScannedQueries);
Report.SetNumberField("maxEstimatedItemsPerOption", MaxEstimatedItemsPerOption);
Report.SetNumberField("minAllowedGridSpacingCm", MinAllowedGridSpacingCm);
Report.SetNumberField("peakEstimatedItems", PeakEstimatedItems);
Report.SetNumberField("flaggedOptionCount", OverBudgetOptions.Num());
Report.SetArrayField("flaggedOptions", OverBudgetOptions);

if (OverBudgetOptions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} EQS generator options exceeding point-density budgets (peak {} items).", OverBudgetOptions.Num(), PeakEstimatedItems);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UEnvQuery assets stay within grid point-density budgets (peak {} items).", ScannedQueries, PeakEstimatedItems);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
