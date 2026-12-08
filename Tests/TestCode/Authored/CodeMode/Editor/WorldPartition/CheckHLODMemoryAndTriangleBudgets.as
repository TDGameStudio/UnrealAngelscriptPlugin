/**
 * @version v1
 * @summary Audits AWorldPartitionHLOD actors against per-cell triangle count, draw call, and texture VRAM memory budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-hlod-memory-and-triangle-budgets
 */
/**
 * @begin check-hlod-memory-and-triangle-budgets
 * @summary Sums StaticMesh LOD0 triangles, material sections, and texture VRAM on each AWorldPartitionHLOD actor and flags budget overruns.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for HLOD memory and triangle budget audit.");
}

const int32 MaxTrianglesPerHlodCell = 50000;
const int32 MaxDrawCallsPerHlodCell = 16;
const float64 MaxTextureVramMB = 24.0;

TArray<AWorldPartitionHLOD> HlodActors;
GetAllActorsOfClass(HlodActors);

int32 TotalTriangles = 0;
float64 TotalVramMB = 0.0;
FJsonArray OverBudgetHlodCells;

for (int32 Index = 0; Index < HlodActors.Num(); ++Index)
{
	AWorldPartitionHLOD HlodActor = HlodActors[Index];
	if (HlodActor == nullptr)
	{
		continue;
	}

	int32 CellTriangles = 0;
	int32 CellDrawCalls = 0;
	float64 CellVramBytes = 0.0;

	TArray<UStaticMeshComponent> MeshComps;
	HlodActor.GetComponentsByClass(MeshComps);

	for (int32 CompIdx = 0; CompIdx < MeshComps.Num(); ++CompIdx)
	{
		UStaticMeshComponent Comp = MeshComps[CompIdx];
		if (Comp == nullptr || Comp.GetStaticMesh() == nullptr)
		{
			continue;
		}

		UStaticMesh Mesh = Comp.GetStaticMesh();
		CellTriangles += Mesh.GetNumTriangles(0);
		CellDrawCalls += Comp.GetNumMaterials();

		for (int32 MatIdx = 0; MatIdx < Comp.GetNumMaterials(); ++MatIdx)
		{
			UMaterialInterface Mat = Comp.GetMaterial(MatIdx);
			if (Mat == nullptr)
			{
				continue;
			}

			TArray<UTexture> UsedTextures;
			Mat.GetUsedTextures(UsedTextures, EMaterialQualityLevel::High, true, ERHIFeatureLevel::SM6, true);
			for (int32 TexIdx = 0; TexIdx < UsedTextures.Num(); ++TexIdx)
			{
				if (UsedTextures[TexIdx] != nullptr)
				{
					CellVramBytes += float64(UsedTextures[TexIdx].CalcTextureMemorySizeEnum(TMC_AllMipsBiased));
				}
			}
		}
	}

	float64 CellVramMB = CellVramBytes / (1024.0 * 1024.0);
	TotalTriangles += CellTriangles;
	TotalVramMB += CellVramMB;

	if (CellTriangles > MaxTrianglesPerHlodCell || CellDrawCalls > MaxDrawCallsPerHlodCell || CellVramMB > MaxTextureVramMB)
	{
		FJsonObject Entry;
		Entry.SetStringField("hlodLabel", HlodActor.GetActorNameOrLabel());
		Entry.SetNumberField("lodLevel", HlodActor.GetLODLevel());
		Entry.SetNumberField("triangles", CellTriangles);
		Entry.SetNumberField("drawCalls", CellDrawCalls);
		Entry.SetNumberField("textureVramMB", CellVramMB);
		OverBudgetHlodCells.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("hlodActorCount", HlodActors.Num());
Report.SetNumberField("totalTriangles", TotalTriangles);
Report.SetNumberField("totalTextureVramMB", TotalVramMB);
Report.SetNumberField("overBudgetCellCount", OverBudgetHlodCells.Num());
Report.SetArrayField("overBudgetHlodCells", OverBudgetHlodCells);

if (OverBudgetHlodCells.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} HLOD cells exceeding triangle, draw call, or VRAM budgets.", OverBudgetHlodCells.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} HLOD cells ({} tris, {} MB VRAM) within budgets.", HlodActors.Num(), TotalTriangles, TotalVramMB);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
