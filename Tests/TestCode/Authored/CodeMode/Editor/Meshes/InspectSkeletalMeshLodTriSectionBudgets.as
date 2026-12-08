/**
 * @version v1
 * @summary Audits USkeletalMesh LOD render data for triangle budgets, draw-call section counts, and adequate reduction between LOD0 and LOD1.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-skeletal-mesh-lod-tri-section-budgets
 */
/**
 * @begin inspect-skeletal-mesh-lod-tri-section-budgets
 * @summary Reads FSkeletalMeshRenderData::LODRenderData across character skeletal meshes to flag excessive LOD0 triangles, too many sections, or weak LOD1 reduction.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 MaxLod0Triangles = 65000;
int32 MaxSections = 6;
FJsonArray Violations;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(Assets[Index].GetAsset());
	if (SkelMesh == nullptr)
	{
		continue;
	}

	const FSkeletalMeshRenderData& RenderData = SkelMesh.GetResourceForRendering();
	int32 NumLods = RenderData.LODRenderData.Num();
	if (NumLods == 0)
	{
		continue;
	}

	AuditedCount += 1;
	const FSkeletalMeshLODRenderData& Lod0 = RenderData.LODRenderData[0];
	int32 Lod0Tris = Lod0.GetTotalFaces();
	int32 Lod0Sections = Lod0.RenderSections.Num();
	int32 Lod1Tris = NumLods > 1 ? RenderData.LODRenderData[1].GetTotalFaces() : Lod0Tris;
	float Lod1Ratio = Lod0Tris > 0 ? float(Lod1Tris) / float(Lod0Tris) : 1.0;

	bool bWeakReduction = NumLods < 3 || Lod1Ratio > 0.65;
	if (Lod0Tris > MaxLod0Triangles || Lod0Sections > MaxSections || bWeakReduction)
	{
		FJsonObject Item;
		Item.SetStringField("asset", SkelMesh.GetPathName());
		Item.SetNumberField("lodCount", NumLods);
		Item.SetNumberField("lod0Triangles", Lod0Tris);
		Item.SetNumberField("lod0Sections", Lod0Sections);
		Item.SetNumberField("lod1RetentionRatio", Lod1Ratio);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedCharacters", AuditedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited LOD triangle and section budgets on {} skeletal meshes; found {} violations.", AuditedCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
