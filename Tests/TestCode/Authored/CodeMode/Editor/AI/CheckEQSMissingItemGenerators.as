/**
 * @summary Audits UEnvQuery assets under /Game for empty Options arrays, null UEnvQueryGenerator entries, or generators missing an ItemType class.
 * @topic CodeMode, EditorTest, Editor, AI, CodeModeEditor, Status:PendingBind, Fixture:EditorAssetSandbox, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:EQSInspect
 */

/**
 * @begin check-eqs-missing-item-generators
 * @summary Inspects UEnvQuery::GetOptions() across all EQS assets to catch queries with zero options, null generators, or invalid generator ItemType classes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedQueries = 0;
int32 EmptyOptionQueries = 0;
int32 NullGeneratorOptions = 0;
int32 MissingItemTypeCount = 0;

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

	if (Options.Num() == 0)
	{
		EmptyOptionQueries += 1;
		FJsonObject Item;
		Item.SetStringField("envQueryPath", Query.GetPathName());
		Item.SetNumberField("optionIndex", -1);
		Item.SetStringField("issue", "NoQueryOptions");
		Issues.AddObject(Item);
		continue;
	}

	for (int32 OptIdx = 0; OptIdx < Options.Num(); ++OptIdx)
	{
		UEnvQueryOption Option = Options[OptIdx];
		if (Option == nullptr || Option.Generator == nullptr)
		{
			NullGeneratorOptions += 1;
			FJsonObject Item;
			Item.SetStringField("envQueryPath", Query.GetPathName());
			Item.SetNumberField("optionIndex", OptIdx);
			Item.SetStringField("issue", "NullItemGenerator");
			Issues.AddObject(Item);
			continue;
		}

		if (Option.Generator.ItemType == nullptr)
		{
			MissingItemTypeCount += 1;
			FJsonObject Item;
			Item.SetStringField("envQueryPath", Query.GetPathName());
			Item.SetNumberField("optionIndex", OptIdx);
			Item.SetStringField("generatorClass", Option.Generator.GetClass().GetName());
			Item.SetStringField("issue", "NullGeneratorItemType");
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedEnvQueries", ScannedQueries);
Report.SetNumberField("emptyOptionQueries", EmptyOptionQueries);
Report.SetNumberField("nullGeneratorOptions", NullGeneratorOptions);
Report.SetNumberField("missingItemTypeCount", MissingItemTypeCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} missing or invalid EQS item generator issues across {} UEnvQuery assets.", Issues.Num(), ScannedQueries);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UEnvQuery assets have valid options, generators, and ItemType definitions.", ScannedQueries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
