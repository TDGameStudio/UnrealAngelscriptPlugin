/**
 * @version v1
 * @summary Batch re-renders StaticMesh asset thumbnails with standardized 3/4 isometric camera pitch, yaw, and zoom overrides via ThumbnailTools.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * batch-rerender-static-mesh-custom-angle-thumbnails
 */
/**
 * @begin batch-rerender-static-mesh-custom-angle-thumbnails
 * @summary Configures USceneThumbnailInfo orbit angles on StaticMeshes under /Game/Art/Props/ and regenerates 256x256 package thumbnails.
 * @topic CodeMode
 */
FName TargetFolder = FName("/Game/Art/Props/Furniture");
float StandardOrbitPitch = -22.5f;
float StandardOrbitYaw = 135.0f;
float StandardOrbitZoom = 0.0f;
int32 ThumbnailResolution = 256;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(TargetFolder, Assets, true);

int32 RerenderedCount = 0;
int32 FailedCount = 0;
FJsonArray UpdatedPackages;
FJsonArray FailedPackages;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	if (FString::Format("{}", Assets[Idx].AssetClassPath.AssetName) != "StaticMesh")
	{
		continue;
	}

	UStaticMesh Mesh = Cast<UStaticMesh>(Assets[Idx].GetAsset());
	if (Mesh == nullptr)
	{
		FailedCount += 1;
		FailedPackages.AddString(FString::Format("{}", Assets[Idx].PackageName));
		continue;
	}

	USceneThumbnailInfo ThumbInfo = Cast<USceneThumbnailInfo>(Mesh.ThumbnailInfo);
	if (ThumbInfo == nullptr)
	{
		ThumbInfo = ThumbnailTools::CreateSceneThumbnailInfoForAsset(Mesh);
	}

	if (ThumbInfo != nullptr)
	{
		Mesh.Modify();
		ThumbInfo.OrbitPitch = StandardOrbitPitch;
		ThumbInfo.OrbitYaw = StandardOrbitYaw;
		ThumbInfo.OrbitZoom = StandardOrbitZoom;
	}

	bool bRendered = ThumbnailTools::RenderAndCacheThumbnail(Mesh, ThumbnailResolution, ThumbnailResolution);
	if (bRendered)
	{
		RerenderedCount += 1;
		UpdatedPackages.AddString(FString::Format("{}", Assets[Idx].PackageName));
	}
	else
	{
		FailedCount += 1;
		FailedPackages.AddString(FString::Format("{}", Assets[Idx].PackageName));
	}
}

FJsonObject Report;
Report.SetStringField("targetFolder", FString::Format("{}", TargetFolder));
Report.SetNumberField("orbitPitch", StandardOrbitPitch);
Report.SetNumberField("orbitYaw", StandardOrbitYaw);
Report.SetNumberField("resolution", ThumbnailResolution);
Report.SetNumberField("rerenderedCount", RerenderedCount);
Report.SetNumberField("failedCount", FailedCount);
Report.SetArrayField("updatedPackages", UpdatedPackages);
Report.SetArrayField("failedPackages", FailedPackages);

if (FailedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Custom-angle thumbnail batch completed with {} updated and {} failures.", RerenderedCount, FailedCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Successfully re-rendered {} StaticMesh thumbnails at ({}, {}).", RerenderedCount, StandardOrbitPitch, StandardOrbitYaw);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
