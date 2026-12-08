/**
 * @version v1
 * @summary Audits Base Pass pixel shader instruction counts across project materials using FMaterialStatsUtils and flags shaders exceeding platform budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-base-pass-pixel-shader-instructions
 */
/**
 * @begin check-base-pass-pixel-shader-instructions
 * @summary Queries FMaterialStatsUtils Base Pass pixel shader instruction counts for all /Game materials and ranks offenders above 250 instructions.
 * @topic CodeMode
 */
int32 PixelInstructionBudget = 250;
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FJsonArray OverBudgetShaders;
int32 InspectedCount = 0;
int32 PeakInstructions = 0;
FString HeaviestMaterial = "None";

for (int32 Index = 0; Index < Materials.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", Materials[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterial Material = Cast<UMaterial>(Materials[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	FMaterialShaderStats Stats = MaterialAudit::GetShaderStats(Material, EShaderPlatform::SP_PCD3D_SM6);
	int32 BasePassPixelInstructions = Stats.BasePassPixelShaderInstructions;

	if (BasePassPixelInstructions > PeakInstructions)
	{
		PeakInstructions = BasePassPixelInstructions;
		HeaviestMaterial = Material.GetPathName();
	}

	if (BasePassPixelInstructions > PixelInstructionBudget)
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("basePassPixelInstructions", BasePassPixelInstructions);
		Entry.SetNumberField("overBudgetBy", BasePassPixelInstructions - PixelInstructionBudget);
		Entry.SetStringField("blendMode", FString::Format("{}", Material.BlendMode));
		OverBudgetShaders.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("budgetInstructions", PixelInstructionBudget);
Report.SetNumberField("inspectedMaterials", InspectedCount);
Report.SetNumberField("overBudgetCount", OverBudgetShaders.Num());
Report.SetNumberField("peakPixelInstructions", PeakInstructions);
Report.SetStringField("heaviestMaterial", HeaviestMaterial);
Report.SetArrayField("offenders", OverBudgetShaders);

if (OverBudgetShaders.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} materials exceeding {} Base Pass pixel instructions (peak: {}).", OverBudgetShaders.Num(), PixelInstructionBudget, PeakInstructions);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} materials passed the {} Base Pass pixel instruction budget.", InspectedCount, PixelInstructionBudget);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
