/**
 * @version v1
 * @summary Audits UEnvQuery generators, tests, and UEnvQueryContext references for deprecated classes or expensive Blueprint-based generators.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQSInspect
 *
 * check-eqs-old-generator-context-classes
 */
/**
 * @begin check-eqs-old-generator-context-classes
 * @summary Inspects every UEnvQueryOption generator, test, and context class reference under /Game to flag deprecated classes, Blueprint-authored generators, and null context classes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Findings;
int32 ScannedQueries = 0;
int32 BlueprintGeneratorCount = 0;
int32 DeprecatedClassCount = 0;
int32 NullContextCount = 0;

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

		UClass GenClass = Option.Generator.GetClass();
		if (GenClass.IsChildOf(UEnvQueryGenerator_BlueprintBase::StaticClass()))
		{
			BlueprintGeneratorCount += 1;
			FJsonObject Item;
			Item.SetStringField("envQueryPath", Query.GetPathName());
			Item.SetNumberField("optionIndex", OptIdx);
			Item.SetStringField("classPath", GenClass.GetPathName());
			Item.SetStringField("issue", "BlueprintGeneratorPerformanceRisk");
			Findings.AddObject(Item);
		}

		if (EQSAudit::IsClassDeprecated(GenClass))
		{
			DeprecatedClassCount += 1;
			FJsonObject Item;
			Item.SetStringField("envQueryPath", Query.GetPathName());
			Item.SetNumberField("optionIndex", OptIdx);
			Item.SetStringField("classPath", GenClass.GetPathName());
			Item.SetStringField("issue", "DeprecatedGeneratorClass");
			Findings.AddObject(Item);
		}

		TArray<FString> ContextIssues;
		EQSAudit::ValidateOptionContextClasses(Option, ContextIssues);
		for (int32 CIdx = 0; CIdx < ContextIssues.Num(); ++CIdx)
		{
			NullContextCount += 1;
			FJsonObject Item;
			Item.SetStringField("envQueryPath", Query.GetPathName());
			Item.SetNumberField("optionIndex", OptIdx);
			Item.SetStringField("detail", ContextIssues[CIdx]);
			Item.SetStringField("issue", "InvalidOrNullContextClass");
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedEnvQueries", ScannedQueries);
Report.SetNumberField("blueprintGeneratorCount", BlueprintGeneratorCount);
Report.SetNumberField("deprecatedClassCount", DeprecatedClassCount);
Report.SetNumberField("invalidContextCount", NullContextCount);
Report.SetArrayField("findings", Findings);

if (Findings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} EQS generator/context class issues ({} BP generators, {} deprecated, {} invalid contexts).", Findings.Num(), BlueprintGeneratorCount, DeprecatedClassCount, NullContextCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UEnvQuery assets use native, non-deprecated generators and valid context classes.", ScannedQueries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
