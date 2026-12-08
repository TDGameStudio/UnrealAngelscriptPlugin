/**
 * @version v1
 * @summary Gates active changelist Material and MaterialInstance assets against base-pass shader instruction and texture sampler ceilings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:MeshDescription
 * @topic Cap:ClangAutoBind
 *
 * gate-cl-material-instruction-and-sampler-cap
 */
/**
 * @begin gate-cl-material-instruction-and-sampler-cap
 * @summary Queries FMaterialStatsUtils on changelist materials and blocks submission when pixel shader instructions or samplers exceed budget.
 * @topic CodeMode
 */
int32 MaxBasePassInstructions = 260;
int32 MaxTextureSamplers = 12;

TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int32 AuditedMaterials = 0;
int32 PeakInstructions = 0;
int32 PeakSamplers = 0;
FJsonArray OverBudgetMaterials;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString PackageName;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], PackageName))
	{
		continue;
	}

	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPackageName(FName(PackageName), Assets);
	for (int32 AssetIdx = 0; AssetIdx < Assets.Num(); ++AssetIdx)
	{
		FString ClassName = FString::Format("{}", Assets[AssetIdx].AssetClassPath.AssetName);
		if (ClassName != "Material" && ClassName != "MaterialInstanceConstant")
		{
			continue;
		}

		UMaterialInterface Mat = Cast<UMaterialInterface>(Assets[AssetIdx].GetAsset());
		if (Mat == nullptr)
		{
			continue;
		}

		AuditedMaterials += 1;
		FMaterialShaderStats Stats = MaterialAudit::GetShaderStats(Mat);

		if (Stats.BasePassPixelInstructions > PeakInstructions)
		{
			PeakInstructions = Stats.BasePassPixelInstructions;
		}
		if (Stats.TextureSamplerCount > PeakSamplers)
		{
			PeakSamplers = Stats.TextureSamplerCount;
		}

		bool bOverInstr = Stats.BasePassPixelInstructions > MaxBasePassInstructions;
		bool bOverSamplers = Stats.TextureSamplerCount > MaxTextureSamplers;
		if (bOverInstr || bOverSamplers)
		{
			FJsonObject Item;
			Item.SetStringField("packageName", PackageName);
			Item.SetStringField("materialClass", ClassName);
			Item.SetNumberField("basePassInstructions", Stats.BasePassPixelInstructions);
			Item.SetNumberField("textureSamplers", Stats.TextureSamplerCount);
			Item.SetNumberField("vertexInstructions", Stats.VertexShaderInstructions);
			Item.SetBoolField("exceedsInstructionCap", bOverInstr);
			Item.SetBoolField("exceedsSamplerCap", bOverSamplers);
			OverBudgetMaterials.AddObject(Item);
		}
	}
}

bool bGatePassed = OverBudgetMaterials.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedMaterials", AuditedMaterials);
Report.SetNumberField("maxBasePassInstructions", MaxBasePassInstructions);
Report.SetNumberField("maxTextureSamplers", MaxTextureSamplers);
Report.SetNumberField("peakObservedInstructions", PeakInstructions);
Report.SetNumberField("peakObservedSamplers", PeakSamplers);
Report.SetNumberField("overBudgetCount", OverBudgetMaterials.Num());
Report.SetArrayField("overBudgetMaterials", OverBudgetMaterials);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Changelist material shader budget gate failed: {} materials exceed instruction/sampler caps.", OverBudgetMaterials.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Changelist material shader budget gate passed ({} checked, peak {} instr / {} samplers).", AuditedMaterials, PeakInstructions, PeakSamplers);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
