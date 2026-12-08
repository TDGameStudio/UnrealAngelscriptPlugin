/**
 * @version v1
 * @summary Queries FReimportManager registered handlers against project imported asset classes to ensure every importable asset type supports lossless reimport.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ImportPipeline
 *
 * check-reimport-manager-handler-coverage
 */
/**
 * @begin check-reimport-manager-handler-coverage
 * @summary Checks FReimportManager::CanReimport support across representative /Game/ assets of each UClass to expose asset types missing an active FReimportHandler.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TMap<FString, FAssetData> SampleByClass;
for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FString ClassName = FString::Format("{}", Assets[Index].AssetClassPath.AssetName);
	if (!SampleByClass.Contains(ClassName))
	{
		FString SourcePath;
		FString MD5;
		if (ImportAudit::GetAssetImportSourceInfo(Assets[Index], SourcePath, MD5) && !SourcePath.IsEmpty())
		{
			SampleByClass.Add(ClassName, Assets[Index]);
		}
	}
}

FJsonArray CoveredClasses;
FJsonArray UncoveredClasses;
int32 RegisteredHandlerCount = ImportAudit::GetRegisteredReimportHandlerCount();

for (auto& __Pair : SampleByClass)
{
	auto ClassName = __Pair.Key;
	auto SampleAsset = __Pair.Value;
	UObject Obj = SampleAsset.GetAsset();
	if (Obj == nullptr)
	{
		continue;
	}

	bool bCanReimport = ImportAudit::CanReimportObject(Obj);
	FJsonObject Row;
	Row.SetStringField("className", ClassName);
	Row.SetStringField("sampleAssetPath", Obj.GetPathName());
	Row.SetBoolField("canReimport", bCanReimport);

	if (bCanReimport)
	{
		CoveredClasses.AddObject(Row);
	}
	else
	{
		UncoveredClasses.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("registeredReimportHandlers", RegisteredHandlerCount);
Report.SetNumberField("importedClassSampleCount", SampleByClass.Num());
Report.SetNumberField("coveredClassCount", CoveredClasses.Num());
Report.SetNumberField("uncoveredClassCount", UncoveredClasses.Num());
Report.SetArrayField("coveredClasses", CoveredClasses);
Report.SetArrayField("uncoveredClasses", UncoveredClasses);

if (UncoveredClasses.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "FReimportManager audit found {} imported asset classes with no active reimport handler.", UncoveredClasses.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} sampled imported asset classes are covered by {} registered reimport handlers.", CoveredClasses.Num(), RegisteredHandlerCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
