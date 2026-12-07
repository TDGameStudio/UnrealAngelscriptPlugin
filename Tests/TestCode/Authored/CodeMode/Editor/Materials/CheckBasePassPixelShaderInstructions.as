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
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"Material"), Materials);

FJsonArray OverBudgetShaders;
int32 InspectedCount = 0;
int32 PeakInstructions = 0;
FString HeaviestMaterial = "None";

for (int32 Index = 0; Index < Materials.Num(); ++Index)
{
	FString PackageStr = f"{Materials[Index].PackageName}";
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
		Entry.SetStringField("blendMode", f"{Material.BlendMode}");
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
	Warning(f"Found {OverBudgetShaders.Num()} materials exceeding {PixelInstructionBudget} Base Pass pixel instructions (peak: {PeakInstructions}).");
}
else
{
	Log(f"All {InspectedCount} materials passed the {PixelInstructionBudget} Base Pass pixel instruction budget.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
