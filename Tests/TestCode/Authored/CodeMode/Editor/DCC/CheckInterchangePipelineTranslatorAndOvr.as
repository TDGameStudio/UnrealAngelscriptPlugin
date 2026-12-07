/**
 * @version v1
 * @summary Inspects UInterchangeAssetImportData on imported meshes and textures to verify approved studio Interchange pipeline stacks were applied.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-interchange-pipeline-translator-and-ovr
 */
/**
 * @begin check-interchange-pipeline-translator-and-ovr
 * @summary Checks UInterchangeAssetImportData translator types and pipeline stack names under /Game/Art/Imports to flag ad-hoc default pipeline imports.
 * @topic CodeMode
 */
TArray<FAssetData> ImportedAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Art/Imports", ImportedAssets, true);

int32 InterchangeAssetsChecked = 0;
int32 NonStudioPipelineCount = 0;
int32 LegacyFbxCount = 0;
TMap<FString, int32> TranslatorHistogram;
FJsonArray NonCompliantImports;

for (int32 Index = 0; Index < ImportedAssets.Num(); ++Index)
{
	FAssetData Asset = ImportedAssets[Index];
	FName ClassName = Asset.AssetClassPath.AssetName;
	if (ClassName != n"StaticMesh" && ClassName != n"SkeletalMesh" && ClassName != n"Texture2D")
	{
		continue;
	}

	UObject Obj = Asset.GetAsset();
	if (Obj == nullptr)
	{
		continue;
	}

	FString TranslatorName;
	TArray<FString> PipelineStackNames;
	bool bUsesInterchange = InterchangeAudit::GetAssetImportPipelineInfo(Obj, TranslatorName, PipelineStackNames);
	if (!bUsesInterchange)
	{
		LegacyFbxCount += 1;
		continue;
	}

	InterchangeAssetsChecked += 1;
	int32 PrevTrans = 0;
	if (TranslatorHistogram.Find(TranslatorName, PrevTrans))
	{
		TranslatorHistogram[TranslatorName] = PrevTrans + 1;
	}
	else
	{
		TranslatorHistogram.Add(TranslatorName, 1);
	}

	bool bHasStudioPipeline = false;
	for (int32 PipeIdx = 0; PipeIdx < PipelineStackNames.Num(); ++PipeIdx)
	{
		if (PipelineStackNames[PipeIdx].StartsWith("Studio_") || PipelineStackNames[PipeIdx].Contains("ApprovedPipeline"))
		{
			bHasStudioPipeline = true;
			break;
		}
	}

	if (!bHasStudioPipeline)
	{
		NonStudioPipelineCount += 1;
		FJsonArray PipeJson;
		for (int32 PipeIdx = 0; PipeIdx < PipelineStackNames.Num(); ++PipeIdx)
		{
			PipeJson.AddString(PipelineStackNames[PipeIdx]);
		}

		FJsonObject Hit;
		Hit.SetStringField("packageName", f"{Asset.PackageName}");
		Hit.SetStringField("translator", TranslatorName);
		Hit.SetArrayField("pipelines", PipeJson);
		NonCompliantImports.AddObject(Hit);
	}
}

FJsonObject TranslatorJson;
for (auto TransKey, auto TransCount : TranslatorHistogram)
{
	TranslatorJson.SetNumberField(TransKey, TransCount);
}

FJsonObject Report;
Report.SetNumberField("interchangeAssetsChecked", InterchangeAssetsChecked);
Report.SetNumberField("legacyNonInterchangeCount", LegacyFbxCount);
Report.SetNumberField("nonStudioPipelineCount", NonStudioPipelineCount);
Report.SetObjectField("translatorHistogram", TranslatorJson);
Report.SetArrayField("nonCompliantImports", NonCompliantImports);

if (NonStudioPipelineCount > 0)
{
	Warning(f"Interchange pipeline audit found {NonStudioPipelineCount} assets imported without an approved Studio_ pipeline stack.");
}
else
{
	Log(f"Interchange pipeline audit passed across {InterchangeAssetsChecked} assets ({LegacyFbxCount} legacy imports skipped).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
