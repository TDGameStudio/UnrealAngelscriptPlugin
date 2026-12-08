/**
 * @version v1
 * @summary Detects unwelded coincident vertices in FMeshDescription by hashing quantized millimeter-grid positions to flag vertex cache waste.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * detect-duplicate-overlapping-mesh-vertices
 */
/**
 * @begin detect-duplicate-overlapping-mesh-vertices
 * @summary Quantizes vertex positions in LOD0 FMeshDescription to 0.1 cm buckets and reports meshes with a high ratio of coincident unwelded vertices.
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

	TSet<FString> UniqueBuckets;
	int32 TotalVerts = MeshDesc.Vertices().Num();
	int32 DuplicateVerts = 0;

	for (FVertexID VertId : MeshDesc.Vertices().GetElementIDs())
	{
		FVector3f P = Positions[VertId];
		int32 Qx = FMath::RoundToInt(P.X * 10.0);
		int32 Qy = FMath::RoundToInt(P.Y * 10.0);
		int32 Qz = FMath::RoundToInt(P.Z * 10.0);
		FString Key = FString::Format("{}_{}_{}", Qx, Qy, Qz);

		if (UniqueBuckets.Contains(Key))
		{
			DuplicateVerts += 1;
		}
		else
		{
			UniqueBuckets.Add(Key);
		}
	}

	float DuplicateRatio = TotalVerts > 0 ? float(DuplicateVerts) / float(TotalVerts) : 0.0;
	if (DuplicateVerts > 50 && DuplicateRatio > 0.15)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("totalVertices", TotalVerts);
		Item.SetNumberField("coincidentVertices", DuplicateVerts);
		Item.SetNumberField("duplicateRatio", DuplicateRatio);
		Offenders.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Checked vertex welding across {} static meshes; flagged {} with >15% coincident vertices.", AuditedCount, Offenders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
