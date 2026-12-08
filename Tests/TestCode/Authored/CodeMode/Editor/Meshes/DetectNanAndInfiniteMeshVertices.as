/**
 * @version v1
 * @summary Scans FMeshDescription vertex positions, normals, and UVs for NaN, infinite, or extreme outlier coordinates that corrupt BVHs and bounding boxes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * detect-nan-and-infinite-mesh-vertices
 */
/**
 * @begin detect-nan-and-infinite-mesh-vertices
 * @summary Checks every vertex position and UV channel in LOD0 FMeshDescription for non-finite floats or coordinates beyond 1,000,000 cm.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

float ExtremeCoordLimitCm = 1000000.0;
FJsonArray CorruptedMeshes;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FMeshDescription MeshDesc = StaticMesh.GetMeshDescription(0);
	if (!MeshDesc.IsValid())
	{
		continue;
	}

	AuditedCount += 1;
	FStaticMeshConstAttributes Attrs(MeshDesc);
	auto Positions = Attrs.GetVertexPositions();
	auto UVs = Attrs.GetVertexInstanceUVs();

	int32 NonFinitePositions = 0;
	int32 ExtremeOutliers = 0;
	int32 NonFiniteUvs = 0;

	for (FVertexID VertId : MeshDesc.Vertices().GetElementIDs())
	{
		FVector3f Pos = Positions[VertId];
		if (!FMath::IsFinite(Pos.X) || !FMath::IsFinite(Pos.Y) || !FMath::IsFinite(Pos.Z))
		{
			NonFinitePositions += 1;
		}
		else if (FMath::Abs(Pos.X) > ExtremeCoordLimitCm || FMath::Abs(Pos.Y) > ExtremeCoordLimitCm || FMath::Abs(Pos.Z) > ExtremeCoordLimitCm)
		{
			ExtremeOutliers += 1;
		}
	}

	int32 NumUvChannels = UVs.GetNumChannels();
	for (FVertexInstanceID InstId : MeshDesc.VertexInstances().GetElementIDs())
	{
		for (int32 Ch = 0; Ch < NumUvChannels; ++Ch)
		{
			FVector2f Uv = UVs.Get(InstId, Ch);
			if (!FMath::IsFinite(Uv.X) || !FMath::IsFinite(Uv.Y))
			{
				NonFiniteUvs += 1;
			}
		}
	}

	if (NonFinitePositions > 0 || ExtremeOutliers > 0 || NonFiniteUvs > 0)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("nonFinitePositions", NonFinitePositions);
		Item.SetNumberField("extremeOutliers", ExtremeOutliers);
		Item.SetNumberField("nonFiniteUvs", NonFiniteUvs);
		CorruptedMeshes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("corruptedCount", CorruptedMeshes.Num());
Report.SetArrayField("corruptedMeshes", CorruptedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} static meshes for NaN/Inf/outlier geometry; found {} corrupted assets.", AuditedCount, CorruptedMeshes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
