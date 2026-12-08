/**
 * @version v1
 * @summary Audits Nanite fallback error, preserve-area, and keep-triangle settings across foliage and architecture static meshes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-nanite-fallback-preserve-area
 */
/**
 * @begin check-nanite-fallback-preserve-area
 * @summary Inspects UStaticMesh::NaniteSettings via Clang-bound C++ fields to flag foliage lacking bPreserveArea and architecture with heavy fallback proxies.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray Issues;
int32 NaniteCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	const FMeshNaniteSettings& Nanite = StaticMesh.GetNaniteSettings();
	if (!Nanite.bEnabled)
	{
		continue;
	}

	NaniteCount += 1;
	FString AssetPath = StaticMesh.GetPathName();
	bool bIsFoliage = AssetPath.Contains("/Foliage/");
	bool bMissingPreserveArea = bIsFoliage && !Nanite.bPreserveArea;
	bool bHeavyFallback = Nanite.FallbackPercentTriangles > 0.25 && Nanite.FallbackRelativeError < 0.5;
	bool bTrimUnused = Nanite.KeepPercentTriangles >= 1.0 && Nanite.TrimRelativeError <= 0.0;

	if (bMissingPreserveArea || bHeavyFallback)
	{
		FJsonObject Item;
		Item.SetStringField("asset", AssetPath);
		Item.SetBoolField("isFoliage", bIsFoliage);
		Item.SetBoolField("preserveArea", Nanite.bPreserveArea);
		Item.SetNumberField("fallbackPercentTriangles", Nanite.FallbackPercentTriangles);
		Item.SetNumberField("fallbackRelativeError", Nanite.FallbackRelativeError);
		Item.SetBoolField("untrimmedFullSource", bTrimUnused);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("naniteAssetCount", NaniteCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Nanite static meshes; found {} preserve-area or fallback proxy configuration issues.", NaniteCount, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
