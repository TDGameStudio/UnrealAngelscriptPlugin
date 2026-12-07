/**
 * @version v1
 * @summary Checks Nanite-enabled StaticMeshes for compliant fallback mesh relative error and triangle percentage budgets for non-Nanite platforms such as Switch and Mobile.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-console-nanite-fallback-mesh-error-lim
 */
/**
 * @begin check-console-nanite-fallback-mesh-error-lim
 * @summary Audits Nanite StaticMeshes under /Game/Environment to ensure FallbackTarget, FallbackRelativeError, and FallbackPercentTriangles produce clean non-Nanite fallback geometry.
 * @topic CodeMode
 */
TArray<FAssetData> EnvAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Environment", EnvAssets, true);

const float32 MaxFallbackRelativeError = 2.0f;
const int32 MaxFallbackTriangles = 20000;
int32 NaniteMeshesScanned = 0;
int32 OverErrorCount = 0;
int32 OverFallbackTrisCount = 0;
int32 ZeroFallbackCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < EnvAssets.Num(); ++Index)
{
	FAssetData Asset = EnvAssets[Index];
	if (Asset.AssetClassPath.AssetName != n"StaticMesh")
	{
		continue;
	}

	UStaticMesh Mesh = Cast<UStaticMesh>(Asset.GetAsset());
	if (Mesh == nullptr)
	{
		continue;
	}

	bool bNaniteEnabled = false;
	float32 FallbackRelError = 0.0f;
	float32 FallbackPctTris = 0.0f;
	int32 FallbackTriCount = 0;
	MeshAudit::GetNaniteFallbackSettings(Mesh, bNaniteEnabled, FallbackRelError, FallbackPctTris, FallbackTriCount);

	if (!bNaniteEnabled)
	{
		continue;
	}

	NaniteMeshesScanned += 1;
	bool bTooHighError = FallbackRelError > MaxFallbackRelativeError;
	bool bTooHeavyFallback = FallbackTriCount > MaxFallbackTriangles;
	bool bEmptyFallback = FallbackTriCount <= 0;

	if (bTooHighError)
	{
		OverErrorCount += 1;
	}
	if (bTooHeavyFallback)
	{
		OverFallbackTrisCount += 1;
	}
	if (bEmptyFallback)
	{
		ZeroFallbackCount += 1;
	}

	if (bTooHighError || bTooHeavyFallback || bEmptyFallback)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", f"{Asset.PackageName}");
		Hit.SetNumberField("fallbackRelativeError", FallbackRelError);
		Hit.SetNumberField("fallbackPercentTriangles", FallbackPctTris);
		Hit.SetNumberField("fallbackTriangles", FallbackTriCount);
		Violations.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("naniteMeshesScanned", NaniteMeshesScanned);
Report.SetNumberField("overRelativeErrorCount", OverErrorCount);
Report.SetNumberField("overFallbackTriangleCount", OverFallbackTrisCount);
Report.SetNumberField("emptyFallbackCount", ZeroFallbackCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	Warning(f"Nanite fallback audit flagged {Violations.Num()} meshes ({OverErrorCount} high error, {OverFallbackTrisCount} heavy fallback, {ZeroFallbackCount} empty fallback).");
}
else
{
	Log(f"Nanite fallback audit passed across {NaniteMeshesScanned} Nanite StaticMeshes.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
