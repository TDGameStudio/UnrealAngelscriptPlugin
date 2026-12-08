/**
 * @version v1
 * @summary Inspect camera and APlayerCameraManager post-process blend caches via Clang auto-bind to detect leaked vignette, exposure, or DOF overrides.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CameraDiagnostics
 *
 * check-camera-post-process-leakage
 */
/**
 * @begin check-camera-post-process-leakage
 * @summary Queries APlayerCameraManager::PostProcessBlendCache internals to detect lingering post-process overrides that degrade scene clarity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for camera post-process leakage audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray LeakedOverrides;
int32 TotalBlends = 0;

for (int32 CtrlIdx = 0; CtrlIdx < Controllers.Num(); ++CtrlIdx)
{
	APlayerController PC = Controllers[CtrlIdx];
	if (PC == nullptr || PC.PlayerCameraManager == nullptr)
	{
		continue;
	}

	TArray<FCameraPostProcessBlendSnapshot> Blends;
	CameraDebug::GetPostProcessBlendCache(PC.PlayerCameraManager, Blends);
	TotalBlends += Blends.Num();

	for (int32 BlendIdx = 0; BlendIdx < Blends.Num(); ++BlendIdx)
	{
		FCameraPostProcessBlendSnapshot Snap = Blends[BlendIdx];
		bool bExtremeExposure = Snap.bOverrideAutoExposureBias && FMath::Abs(Snap.AutoExposureBias) > 4.0;
		bool bHeavyVignette = Snap.bOverrideVignetteIntensity && Snap.VignetteIntensity > 0.85;
		bool bStrongBloom = Snap.bOverrideBloomIntensity && Snap.BloomIntensity > 3.0;

		if (Snap.BlendWeight > 0.05 && (bExtremeExposure || bHeavyVignette || bStrongBloom))
		{
			FJsonObject Item;
			Item.SetStringField("controller", PC.GetActorNameOrLabel());
			Item.SetNumberField("blendWeight", Snap.BlendWeight);
			Item.SetBoolField("extremeExposureBias", bExtremeExposure);
			Item.SetBoolField("heavyVignette", bHeavyVignette);
			Item.SetBoolField("strongBloom", bStrongBloom);
			LeakedOverrides.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("totalPostProcessBlends", TotalBlends);
Report.SetNumberField("leakCount", LeakedOverrides.Num());
Report.SetArrayField("leakedOverrides", LeakedOverrides);

UE_LOGFMT(LogAngelscript, Log, "Camera post-process cache audit inspected {} active blends ({} suspicious overrides).", TotalBlends, LeakedOverrides.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
