/**
 * @version v1
 * @summary Evaluates the live blended post-process volume stack at the active player camera location to detect unexpected exposure or color overrides.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LightingAndVolumes
 *
 * check-active-post-proc-volume-blend-res-camera
 */
/**
 * @begin check-active-post-proc-volume-blend-res-camera
 * @summary Calls PostProcessDebug::EvaluateBlendedVolumesAtLocation at each player camera position to verify winning priority and final exposure bias.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for camera post-process blend evaluation.");
}

const float32 MinSafeExposureBias = -6.0f;
const float32 MaxSafeExposureBias = 6.0f;

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

int32 EvaluatedCameras = 0;
int32 ExtremeExposureCount = 0;
FJsonArray CameraResults;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	APlayerController Pc = Controllers[Idx];
	if (Pc == nullptr)
	{
		continue;
	}

	FVector CamLoc = Pc.GetActorLocation();
	if (Pc.PlayerCameraManager != nullptr)
	{
		CamLoc = Pc.PlayerCameraManager.GetCameraLocation();
	}

	EvaluatedCameras += 1;
	TArray<FString> ContributingVolumes;
	TArray<float32> EffectiveWeights;
	float32 FinalExposureBias = 0.0f;
	PostProcessDebug::EvaluateBlendedVolumesAtLocation(World, CamLoc, ContributingVolumes, EffectiveWeights, FinalExposureBias);

	bool bExtremeExposure = FinalExposureBias < MinSafeExposureBias || FinalExposureBias > MaxSafeExposureBias;
	if (bExtremeExposure)
	{
		ExtremeExposureCount += 1;
	}

	FJsonArray VolList;
	for (int32 VolIdx = 0; VolIdx < ContributingVolumes.Num(); ++VolIdx)
	{
		FJsonObject V;
		V.SetStringField("volume", ContributingVolumes[VolIdx]);
		V.SetNumberField("effectiveWeight", EffectiveWeights[VolIdx]);
		VolList.AddObject(V);
	}

	FJsonObject Entry;
	Entry.SetStringField("controller", Pc.GetActorNameOrLabel());
	Entry.SetNumberField("contributingVolumeCount", ContributingVolumes.Num());
	Entry.SetNumberField("finalExposureBias", FinalExposureBias);
	Entry.SetBoolField("extremeExposureFlag", bExtremeExposure);
	Entry.SetArrayField("contributingVolumes", VolList);
	CameraResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("evaluatedCameras", EvaluatedCameras);
Report.SetNumberField("extremeExposureCount", ExtremeExposureCount);
Report.SetArrayField("cameraResults", CameraResults);

UE_LOGFMT(LogAngelscript, Log, "Camera post-process blend audit: {} cameras evaluated, {} extreme exposure overrides.", EvaluatedCameras, ExtremeExposureCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
