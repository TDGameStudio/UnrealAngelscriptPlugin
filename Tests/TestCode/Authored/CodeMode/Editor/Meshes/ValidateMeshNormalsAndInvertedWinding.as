/**
 * @version v1
 * @summary Validates FMeshDescription vertex instance normals against geometric triangle face normals to flag inverted winding and unnormalized vectors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * validate-mesh-normals-and-inverted-winding
 */
/**
 * @begin validate-mesh-normals-and-inverted-winding
 * @summary Compares FStaticMeshAttributes vertex instance normals against computed triangle face normals to catch inside-out faces and zero-length normals.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray Offenders;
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
	auto InstanceNormals = Attrs.GetVertexInstanceNormals();

	int32 InvertedCount = 0;
	int32 UnnormalizedCount = 0;
	int32 TotalTriangles = MeshDesc.Triangles().Num();

	for (FTriangleID TriId : MeshDesc.Triangles().GetElementIDs())
	{
		TArray<FVertexInstanceID> TriInsts = MeshDesc.GetTriangleVertexInstances(TriId);
		if (TriInsts.Num() < 3)
		{
			continue;
		}

		FVector P0 = FVector(Positions[MeshDesc.GetVertexInstanceVertex(TriInsts[0])]);
		FVector P1 = FVector(Positions[MeshDesc.GetVertexInstanceVertex(TriInsts[1])]);
		FVector P2 = FVector(Positions[MeshDesc.GetVertexInstanceVertex(TriInsts[2])]);

		FVector FaceNormal = (P1 - P0).CrossProduct(P2 - P0).GetSafeNormal();
		if (FaceNormal.IsNearlyZero())
		{
			continue;
		}

		FVector AvgInstNormal = FVector::ZeroVector;
		for (int32 Corner = 0; Corner < 3; ++Corner)
		{
			FVector N = FVector(InstanceNormals[TriInsts[Corner]]);
			float Len = N.Size();
			if (FMath::Abs(Len - 1.0) > 0.05)
			{
				UnnormalizedCount += 1;
			}
			AvgInstNormal += N;
		}

		if (AvgInstNormal.DotProduct(FaceNormal) < -0.1)
		{
			InvertedCount += 1;
		}
	}

	if (InvertedCount > 0 || UnnormalizedCount > 0)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("totalTriangles", TotalTriangles);
		Item.SetNumberField("invertedNormalTriangles", InvertedCount);
		Item.SetNumberField("unnormalizedVertexInstances", UnnormalizedCount);
		Offenders.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Validated normals across {} static meshes; flagged {} assets with inverted winding or bad normals.", AuditedCount, Offenders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
