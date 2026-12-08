/**
 * @version v1
 * @summary Audits Nanite foliage static meshes to verify bPreserveArea is enabled so distant leaf clusters do not thin out during simplification.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-nanite-preserve-area-on-foliage-meshes
 */
/**
 * @begin check-nanite-preserve-area-on-foliage-meshes
 * @summary Scans /Game/Foliage static meshes with Nanite enabled and flags assets where FMeshNaniteSettings bPreserveArea is false.
 * @topic CodeMode
 */
TArray<FAssetData> FoliageAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Foliage"), FoliageAssets, true);

FJsonArray MissingPreserveArea;
int32 NaniteFoliageCount = 0;

for (int32 Index = 0; Index < FoliageAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(FoliageAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FMeshNaniteAuditInfo NaniteInfo = MeshAudit::GetNaniteSettings(StaticMesh);
	if (!NaniteInfo.bEnabled)
	{
		continue;
	}

	NaniteFoliageCount += 1;
	if (!NaniteInfo.bPreserveArea)
	{
		FJsonObject Entry;
		Entry.SetStringField("meshPath", StaticMesh.GetPathName());
		Entry.SetBoolField("preserveArea", NaniteInfo.bPreserveArea);
		Entry.SetNumberField("fallbackRelativeError", NaniteInfo.FallbackRelativeError);
		Entry.SetNumberField("lod0Triangles", MeshAudit::GetSourceTriangleCount(StaticMesh, 0));
		MissingPreserveArea.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("naniteFoliageMeshes", NaniteFoliageCount);
Report.SetNumberField("missingPreserveAreaCount", MissingPreserveArea.Num());
Report.SetArrayField("missingPreserveArea", MissingPreserveArea);

if (MissingPreserveArea.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Nanite foliage meshes missing bPreserveArea, risking distant canopy thinning.", MissingPreserveArea.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Nanite foliage meshes have bPreserveArea enabled.", NaniteFoliageCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
