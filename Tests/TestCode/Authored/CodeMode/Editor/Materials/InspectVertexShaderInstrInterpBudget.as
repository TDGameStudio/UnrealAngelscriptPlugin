/**
 * @version v1
 * @summary Audits Base Pass vertex shader instruction counts and custom UV interpolator usage on materials using World Position Offset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-vertex-shader-instr-interp-budget
 */
/**
 * @begin inspect-vertex-shader-instr-interp-budget
 * @summary Inspects FMaterialStatsUtils vertex shader instructions and interpolator counts for WPO-enabled materials and flags vertex-bound offenders.
 * @topic CodeMode
 */
int32 VertexInstructionBudget = 160;
int32 MaxInterpolatorScalars = 16;

TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Materials, true);

FJsonArray Offenders;
int32 WpoMaterialCount = 0;

for (int32 Index = 0; Index < Materials.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Materials[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	FMaterialShaderStats Stats = MaterialAudit::GetShaderStats(Material, EShaderPlatform::SP_PCD3D_SM6);
	if (!Stats.bHasWorldPositionOffset)
	{
		continue;
	}

	WpoMaterialCount += 1;
	bool bExceedsVertexBudget = Stats.BasePassVertexShaderInstructions > VertexInstructionBudget;
	bool bExceedsInterpolators = Stats.InterpolatorScalars > MaxInterpolatorScalars;

	if (bExceedsVertexBudget || bExceedsInterpolators)
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("vertexShaderInstructions", Stats.BasePassVertexShaderInstructions);
		Entry.SetNumberField("interpolatorScalars", Stats.InterpolatorScalars);
		Entry.SetBoolField("exceedsVertexBudget", bExceedsVertexBudget);
		Entry.SetBoolField("exceedsInterpolators", bExceedsInterpolators);
		Offenders.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("vertexInstructionBudget", VertexInstructionBudget);
Report.SetNumberField("maxInterpolatorScalars", MaxInterpolatorScalars);
Report.SetNumberField("wpoMaterialsAudited", WpoMaterialCount);
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Audited {} WPO materials; flagged {} exceeding vertex shader or interpolator limits.", WpoMaterialCount, Offenders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
