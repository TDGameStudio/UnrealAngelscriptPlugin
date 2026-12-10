/**
 * @summary Inspects UInterchangeAssetImportData on imported meshes and textures to flag assets whose stored pipeline settings drifted from studio presets.
 * @topic CodeMode, EditorTest, Editor, DCC, CodeModeEditor, Status:PendingBind, Fixture:EditorAssetSandbox, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:InterchangeReimport
 */

/**
 * @begin check-ic-asset-import-data-pipeline-ovr
 * @summary Compares serialized UInterchangePipelineBase properties stored on imported assets against the baseline project pipeline asset.
 * @topic CodeMode
 */
FString BaselinePipelinePath = "/Game/Pipelines/IC_StudioPropMeshPipeline.IC_StudioPropMeshPipeline";

TArray<FAssetData> ArtAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art/Props"), ArtAssets, true);

FJsonArray DriftedAssets;
int32 AuditedInterchangeAssets = 0;

for (int32 Index = 0; Index < ArtAssets.Num(); ++Index)
{
	UObject Asset = ArtAssets[Index].GetAsset();
	if (Asset == nullptr)
	{
		continue;
	}

	UInterchangeAssetImportData ImportData = InterchangeAudit::GetInterchangeImportData(Asset);
	if (ImportData == nullptr)
	{
		continue;
	}

	AuditedInterchangeAssets += 1;
	TArray<FString> DiffFields = InterchangeAudit::DiffPipelineSettingsAgainstPreset(ImportData, BaselinePipelinePath);
	if (DiffFields.Num() > 0)
	{
		FJsonArray DiffArray;
		for (int32 DiffIdx = 0; DiffIdx < DiffFields.Num(); ++DiffIdx)
		{
			DiffArray.AddString(DiffFields[DiffIdx]);
		}

		FJsonObject Entry;
		Entry.SetStringField("assetPath", Asset.GetPathName());
		Entry.SetNumberField("driftedPropertyCount", DiffFields.Num());
		Entry.SetArrayField("driftedProperties", DiffArray);
		DriftedAssets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("baselinePipeline", BaselinePipelinePath);
Report.SetNumberField("auditedInterchangeAssets", AuditedInterchangeAssets);
Report.SetNumberField("driftedAssetCount", DriftedAssets.Num());
Report.SetArrayField("driftedAssets", DriftedAssets);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Interchange-imported assets; {} drifted from baseline pipeline settings.", AuditedInterchangeAssets, DriftedAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
