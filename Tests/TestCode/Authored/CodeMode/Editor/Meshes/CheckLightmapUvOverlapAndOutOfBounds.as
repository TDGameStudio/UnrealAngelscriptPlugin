/**
 * @version v1
 * @summary Audits lightmap UV channel coordinates in FMeshDescription for out-of-bounds values outside [0,1], inverted UV winding, and overlapping triangle footprints.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-lightmap-uv-overlap-and-out-of-bounds
 */
/**
 * @begin check-lightmap-uv-overlap-and-out-of-bounds
 * @summary Inspects the static mesh LightMapCoordinateIndex UV channel via FStaticMeshAttributes for out-of-range coordinates, flipped charts, and high UV coverage overlap.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Architecture"), Assets, true);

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

	FStaticMeshConstAttributes Attrs(MeshDesc);
	auto UVs = Attrs.GetVertexInstanceUVs();
	int32 LmChannel = StaticMesh.GetLightMapCoordinateIndex();
	if (LmChannel < 0 || LmChannel >= UVs.GetNumChannels())
	{
		continue;
	}

	AuditedCount += 1;
	int32 OutOfBoundsVerts = 0;
	int32 FlippedUvTriangles = 0;
	float AccumulatedUvArea = 0.0;

	for (FTriangleID TriId : MeshDesc.Triangles().GetElementIDs())
	{
		TArray<FVertexInstanceID> Insts = MeshDesc.GetTriangleVertexInstances(TriId);
		if (Insts.Num() < 3)
		{
			continue;
		}

		FVector2f U0 = UVs.Get(Insts[0], LmChannel);
		FVector2f U1 = UVs.Get(Insts[1], LmChannel);
		FVector2f U2 = UVs.Get(Insts[2], LmChannel);

		if (U0.X < 0.0 || U0.X > 1.0 || U0.Y < 0.0 || U0.Y > 1.0 ||
			U1.X < 0.0 || U1.X > 1.0 || U1.Y < 0.0 || U1.Y > 1.0 ||
			U2.X < 0.0 || U2.X > 1.0 || U2.Y < 0.0 || U2.Y > 1.0)
		{
			OutOfBoundsVerts += 1;
		}

		float SignedDoubleArea = ((U1.X - U0.X) * (U2.Y - U0.Y)) - ((U2.X - U0.X) * (U1.Y - U0.Y));
		if (SignedDoubleArea < -0.000001)
		{
			FlippedUvTriangles += 1;
		}
		AccumulatedUvArea += FMath::Abs(SignedDoubleArea) * 0.5;
	}

	bool bLikelyOverlap = AccumulatedUvArea > 1.02;
	if (OutOfBoundsVerts > 0 || FlippedUvTriangles > 0 || bLikelyOverlap)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("lightmapChannel", LmChannel);
		Item.SetNumberField("outOfBoundsTriangles", OutOfBoundsVerts);
		Item.SetNumberField("flippedUvTriangles", FlippedUvTriangles);
		Item.SetNumberField("accumulatedUvArea", AccumulatedUvArea);
		Item.SetBoolField("overlapDetected", bLikelyOverlap);
		Offenders.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Audited lightmap UVs on {} architecture meshes; found {} with out-of-bounds, flipped, or overlapping UVs.", AuditedCount, Offenders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
