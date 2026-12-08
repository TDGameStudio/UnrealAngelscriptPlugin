/**
 * @version v1
 * @summary Measures world-space texel density in pixels per centimeter from FMeshDescription triangle areas and UV0 areas against a 10.24 px/cm art target.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * measure-world-space-texel-density
 */
/**
 * @begin measure-world-space-texel-density
 * @summary Computes average texel density (px/cm) assuming a 2048px reference texture on UV0 and flags meshes outside the 5.12 to 20.48 px/cm band.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment/Props"), Assets, true);

float RefTextureResolution = 2048.0;
float MinTargetPxPerCm = 5.12;
float MaxTargetPxPerCm = 20.48;
FJsonArray OutOfBandMeshes;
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
	auto Positions = Attrs.GetVertexPositions();
	auto UVs = Attrs.GetVertexInstanceUVs();
	if (UVs.GetNumChannels() == 0)
	{
		continue;
	}

	AuditedCount += 1;
	float TotalWorldArea = 0.0;
	float TotalUvArea = 0.0;

	for (FTriangleID TriId : MeshDesc.Triangles().GetElementIDs())
	{
		TArray<FVertexInstanceID> Insts = MeshDesc.GetTriangleVertexInstances(TriId);
		if (Insts.Num() < 3)
		{
			continue;
		}

		FVector P0 = FVector(Positions[MeshDesc.GetVertexInstanceVertex(Insts[0])]);
		FVector P1 = FVector(Positions[MeshDesc.GetVertexInstanceVertex(Insts[1])]);
		FVector P2 = FVector(Positions[MeshDesc.GetVertexInstanceVertex(Insts[2])]);
		TotalWorldArea += (P1 - P0).CrossProduct(P2 - P0).Size() * 0.5;

		FVector2f U0 = UVs.Get(Insts[0], 0);
		FVector2f U1 = UVs.Get(Insts[1], 0);
		FVector2f U2 = UVs.Get(Insts[2], 0);
		float UvTriArea = FMath::Abs(((U1.X - U0.X) * (U2.Y - U0.Y)) - ((U2.X - U0.X) * (U1.Y - U0.Y))) * 0.5;
		TotalUvArea += UvTriArea;
	}

	if (TotalWorldArea <= 0.001)
	{
		continue;
	}

	float TexelDensity = RefTextureResolution * FMath::Sqrt(TotalUvArea / TotalWorldArea);
	if (TexelDensity < MinTargetPxPerCm || TexelDensity > MaxTargetPxPerCm)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("texelDensityPxPerCm", TexelDensity);
		Item.SetNumberField("worldSurfaceAreaCm2", TotalWorldArea);
		Item.SetStringField("status", TexelDensity < MinTargetPxPerCm ? "UnderDense" : "OverDense");
		OutOfBandMeshes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("refTextureResolution", RefTextureResolution);
Report.SetNumberField("outOfBandCount", OutOfBandMeshes.Num());
Report.SetArrayField("outOfBandMeshes", OutOfBandMeshes);

UE_LOGFMT(LogAngelscript, Log, "Measured texel density across {} props; found {} outside {}-{} px/cm.", AuditedCount, OutOfBandMeshes.Num(), MinTargetPxPerCm, MaxTargetPxPerCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
