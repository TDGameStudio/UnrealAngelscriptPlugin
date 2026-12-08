/**
 * @version v1
 * @summary Walks FMeshDescription triangles and vertex positions to detect zero-area degenerate triangles and extreme needle-sliver faces.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * detect-degenerate-zero-area-triangles
 */
/**
 * @begin detect-degenerate-zero-area-triangles
 * @summary Computes triangle cross-product area and aspect ratios via FStaticMeshAttributes on LOD0 FMeshDescription to flag degenerate geometry.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

float AreaEpsilon = 0.0001;
float MaxAspectRatio = 100.0;
FJsonArray Offenders;
int32 AuditedMeshes = 0;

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

	AuditedMeshes += 1;
	FStaticMeshConstAttributes Attrs(MeshDesc);
	auto Positions = Attrs.GetVertexPositions();

	int32 ZeroAreaCount = 0;
	int32 SliverCount = 0;
	int32 TotalTriangles = MeshDesc.Triangles().Num();

	for (FTriangleID TriId : MeshDesc.Triangles().GetElementIDs())
	{
		TArray<FVertexID> TriVerts;
		MeshDesc.GetTriangleVertices(TriId, TriVerts);
		if (TriVerts.Num() < 3)
		{
			continue;
		}

		FVector P0 = FVector(Positions[TriVerts[0]]);
		FVector P1 = FVector(Positions[TriVerts[1]]);
		FVector P2 = FVector(Positions[TriVerts[2]]);

		FVector E0 = P1 - P0;
		FVector E1 = P2 - P0;
		FVector E2 = P2 - P1;

		float DoubleArea = E0.CrossProduct(E1).Size();
		float Area = DoubleArea * 0.5;
		if (Area <= AreaEpsilon)
		{
			ZeroAreaCount += 1;
			continue;
		}

		float MaxEdge = FMath::Max(E0.Size(), FMath::Max(E1.Size(), E2.Size()));
		float Altitude = DoubleArea / FMath::Max(MaxEdge, 0.00001);
		if ((MaxEdge / FMath::Max(Altitude, 0.00001)) > MaxAspectRatio)
		{
			SliverCount += 1;
		}
	}

	if (ZeroAreaCount > 0 || SliverCount > 25)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("totalTriangles", TotalTriangles);
		Item.SetNumberField("zeroAreaTriangles", ZeroAreaCount);
		Item.SetNumberField("sliverTriangles", SliverCount);
		Offenders.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedMeshes);
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} static meshes for degenerate triangles; flagged {} assets.", AuditedMeshes, Offenders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
