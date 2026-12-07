/**
 * @version v1
 * @summary Audits Substrate materials across /Game for BSDF slab count, closure complexity, and bytes-per-pixel GBuffer footprint budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-substrate-mat-slab-closure-complexity
 */
/**
 * @begin inspect-substrate-mat-slab-closure-complexity
 * @summary Queries Substrate compilation metrics via MaterialAudit::GetSubstrateStats and flags materials exceeding 2 slabs or 64 bytes per pixel.
 * @topic CodeMode
 */
int32 MaxSlabCountBudget = 2;
int32 MaxBytesPerPixelBudget = 64;

TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"Material"), Materials);

FJsonArray OverBudgetSubstrate;
int32 SubstrateMaterialCount = 0;
int32 PeakBytesPerPixel = 0;
FString HeaviestSubstrateMat = "None";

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

	FSubstrateMaterialStats SubStats = MaterialAudit::GetSubstrateStats(Material, EShaderPlatform::SP_PCD3D_SM6);
	if (!SubStats.bIsSubstrateMaterial)
	{
		continue;
	}

	SubstrateMaterialCount += 1;
	if (SubStats.BytesPerPixel > PeakBytesPerPixel)
	{
		PeakBytesPerPixel = SubStats.BytesPerPixel;
		HeaviestSubstrateMat = Material.GetPathName();
	}

	if (SubStats.SlabCount > MaxSlabCountBudget || SubStats.BytesPerPixel > MaxBytesPerPixelBudget)
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("slabCount", SubStats.SlabCount);
		Entry.SetNumberField("closureCount", SubStats.ClosureCount);
		Entry.SetNumberField("bytesPerPixel", SubStats.BytesPerPixel);
		Entry.SetBoolField("usesSimpleMaterialPath", SubStats.bIsSimpleMaterial);
		OverBudgetSubstrate.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("substrateMaterialsInspected", SubstrateMaterialCount);
Report.SetNumberField("maxSlabCountBudget", MaxSlabCountBudget);
Report.SetNumberField("maxBytesPerPixelBudget", MaxBytesPerPixelBudget);
Report.SetNumberField("peakBytesPerPixel", PeakBytesPerPixel);
Report.SetStringField("heaviestSubstrateMaterial", HeaviestSubstrateMat);
Report.SetNumberField("overBudgetCount", OverBudgetSubstrate.Num());
Report.SetArrayField("overBudgetMaterials", OverBudgetSubstrate);

if (OverBudgetSubstrate.Num() > 0)
{
	Warning(f"Found {OverBudgetSubstrate.Num()} Substrate materials exceeding {MaxSlabCountBudget} slabs or {MaxBytesPerPixelBudget} BPP (peak {PeakBytesPerPixel} BPP).");
}
else
{
	Log(f"All {SubstrateMaterialCount} Substrate materials fit within slab and bytes-per-pixel GBuffer budgets.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
