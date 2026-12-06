/**
 * @version v1
 * @summary Auto-generates a 4-tier triangle-reduction LOD chain for single-LOD hero props that exceed the base vertex budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * auto-generate-reduction-lods-for-props
 */
/**
 * @begin auto-generate-reduction-lods-for-props
 * @summary Builds FStaticMeshReductionOptions with four progressive LOD tiers and applies them via UStaticMeshEditorSubsystem::SetLods.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

FStaticMeshReductionOptions ReductionOptions;
ReductionOptions.bAutoComputeLODScreenSize = false;

FStaticMeshReductionSettings Tier0;
Tier0.PercentTriangles = 1.0;
Tier0.ScreenSize = 1.0;
ReductionOptions.ReductionSettings.Add(Tier0);

FStaticMeshReductionSettings Tier1;
Tier1.PercentTriangles = 0.5;
Tier1.ScreenSize = 0.45;
ReductionOptions.ReductionSettings.Add(Tier1);

FStaticMeshReductionSettings Tier2;
Tier2.PercentTriangles = 0.25;
Tier2.ScreenSize = 0.2;
ReductionOptions.ReductionSettings.Add(Tier2);

FStaticMeshReductionSettings Tier3;
Tier3.PercentTriangles = 0.1;
Tier3.ScreenSize = 0.08;
ReductionOptions.ReductionSettings.Add(Tier3);

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Environment/Props", Assets, true);

FJsonArray GeneratedMeshes;
int32 CandidateCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	int32 LodCount = MeshSubsystem.GetLodCount(StaticMesh);
	int32 Lod0Verts = MeshSubsystem.GetNumberVerts(StaticMesh, 0);
	if (LodCount > 1 || Lod0Verts < 3000)
	{
		continue;
	}

	CandidateCount += 1;
	StaticMesh.Modify();
	int32 NewLodCount = MeshSubsystem.SetLods(StaticMesh, ReductionOptions);

	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetNumberField("lod0Verts", Lod0Verts);
	Entry.SetNumberField("generatedLodCount", NewLodCount);
	GeneratedMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidatesProcessed", CandidateCount);
Report.SetArrayField("generatedMeshes", GeneratedMeshes);

Log(f"Generated 4-tier reduction LOD chains on {GeneratedMeshes.Num()} single-LOD prop meshes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
