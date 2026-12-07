/**
 * @version v1
 * @summary Audits Nanite fallback mesh settings across static meshes to catch bloated 100-percent proxies and overly coarse fallback errors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-nanite-fallback-relative-error
 */
/**
 * @begin check-nanite-fallback-relative-error
 * @summary Inspects FMeshNaniteSettings FallbackTarget, FallbackPercentTriangles, and FallbackRelativeError on all /Game Nanite static meshes.
 * @topic CodeMode
 */
float32 MaxFallbackPercent = 0.25f;
float32 MaxRelativeError = 2.0f;

TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"StaticMesh"), MeshAssets);

FJsonArray BloatedFallbacks;
FJsonArray CoarseFallbacks;
int32 NaniteMeshCount = 0;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	FString PackageStr = f"{MeshAssets[Index].PackageName}";
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UStaticMesh StaticMesh = Cast<UStaticMesh>(MeshAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FMeshNaniteAuditInfo NaniteInfo = MeshAudit::GetNaniteSettings(StaticMesh);
	if (!NaniteInfo.bEnabled)
	{
		continue;
	}

	NaniteMeshCount += 1;
	int32 SourceTris = MeshAudit::GetSourceTriangleCount(StaticMesh, 0);

	if (NaniteInfo.FallbackTarget == ENaniteFallbackTarget::PercentTriangles && NaniteInfo.FallbackPercentTriangles > MaxFallbackPercent && SourceTris > 20000)
	{
		FJsonObject Entry;
		Entry.SetStringField("meshPath", StaticMesh.GetPathName());
		Entry.SetNumberField("sourceTriangles", SourceTris);
		Entry.SetNumberField("fallbackPercentTriangles", NaniteInfo.FallbackPercentTriangles);
		Entry.SetStringField("issue", "High fallback triangle percentage bloats cooked memory and RayTracing/Lumen proxy cost.");
		BloatedFallbacks.AddObject(Entry);
	}
	else if (NaniteInfo.FallbackTarget == ENaniteFallbackTarget::RelativeError && NaniteInfo.FallbackRelativeError > MaxRelativeError)
	{
		FJsonObject Entry;
		Entry.SetStringField("meshPath", StaticMesh.GetPathName());
		Entry.SetNumberField("sourceTriangles", SourceTris);
		Entry.SetNumberField("fallbackRelativeError", NaniteInfo.FallbackRelativeError);
		Entry.SetStringField("issue", "High fallback relative error may cause Lumen or RayTracing silhouette mismatch.");
		CoarseFallbacks.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("naniteMeshesInspected", NaniteMeshCount);
Report.SetNumberField("bloatedFallbackCount", BloatedFallbacks.Num());
Report.SetNumberField("coarseFallbackCount", CoarseFallbacks.Num());
Report.SetArrayField("bloatedFallbacks", BloatedFallbacks);
Report.SetArrayField("coarseFallbacks", CoarseFallbacks);

if (BloatedFallbacks.Num() > 0 || CoarseFallbacks.Num() > 0)
{
	Warning(f"Nanite fallback audit flagged {BloatedFallbacks.Num()} bloated proxies and {CoarseFallbacks.Num()} coarse fallback error configs.");
}
else
{
	Log(f"All {NaniteMeshCount} Nanite static meshes have balanced fallback proxy configurations.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
