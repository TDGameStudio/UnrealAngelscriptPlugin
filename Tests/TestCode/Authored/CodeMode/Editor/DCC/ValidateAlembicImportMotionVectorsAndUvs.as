/**
 * @version v1
 * @summary Validates Alembic UGeometryCache tracks for vertex motion vectors, UV0 channel presence, and compressed vertex precision settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * validate-alembic-import-motion-vectors-and-uvs
 */
/**
 * @begin validate-alembic-import-motion-vectors-and-uvs
 * @summary Checks UGeometryCache assets under /Game/Cinematics and /Game/VFX for missing TSR velocity buffers, missing UV channels, and uncompressed vertex positions.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/VFX", Assets, true);
TArray<FAssetData> CineAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Cinematics", CineAssets, true);
for (int32 AddIdx = 0; AddIdx < CineAssets.Num(); ++AddIdx)
{
	Assets.Add(CineAssets[AddIdx]);
}

int32 CachesChecked = 0;
int32 MissingMotionVectors = 0;
int32 MissingUvs = 0;
int32 UncompressedPositions = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != n"GeometryCache")
	{
		continue;
	}

	UObject CacheObj = Asset.GetAsset();
	if (CacheObj == nullptr)
	{
		continue;
	}

	CachesChecked += 1;
	bool bHasMotionVectors = false;
	bool bHasUv0 = false;
	float32 PositionPrecisionMm = 0.0f;
	GeometryCacheAudit::GetVertexChannelInfo(CacheObj, bHasMotionVectors, bHasUv0, PositionPrecisionMm);

	bool bTooFinePrecision = PositionPrecisionMm > 0.0f && PositionPrecisionMm < 0.005f;
	if (!bHasMotionVectors)
	{
		MissingMotionVectors += 1;
	}
	if (!bHasUv0)
	{
		MissingUvs += 1;
	}
	if (bTooFinePrecision)
	{
		UncompressedPositions += 1;
	}

	if (!bHasMotionVectors || !bHasUv0 || bTooFinePrecision)
	{
		FJsonObject Issue;
		Issue.SetStringField("packageName", f"{Asset.PackageName}");
		Issue.SetBoolField("hasMotionVectors", bHasMotionVectors);
		Issue.SetBoolField("hasUv0", bHasUv0);
		Issue.SetNumberField("positionPrecisionMm", PositionPrecisionMm);
		Findings.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetNumberField("cachesChecked", CachesChecked);
Report.SetNumberField("missingMotionVectorCount", MissingMotionVectors);
Report.SetNumberField("missingUv0Count", MissingUvs);
Report.SetNumberField("excessivePrecisionCount", UncompressedPositions);
Report.SetArrayField("findings", Findings);

if (Findings.Num() > 0)
{
	Warning(f"Alembic channel validation flagged {Findings.Num()} caches ({MissingMotionVectors} lacking motion vectors, {MissingUvs} missing UV0).");
}
else
{
	Log(f"Alembic channel validation passed across {CachesChecked} GeometryCaches.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
