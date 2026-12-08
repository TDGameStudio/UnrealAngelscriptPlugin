/**
 * @version v1
 * @summary Inspects APlayerCameraManager PendingViewTarget blends for stalled or excessively long transitions left by aborted cutscenes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:Camera
 * @topic Cap:RuntimeDeepDebug
 *
 * check-camera-blend-view-target-stall
 */
/**
 * @begin check-camera-blend-view-target-stall
 * @summary Audits ViewTarget and PendingViewTarget blend timers, fade alpha, and camera modifiers on every local APlayerCameraManager.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for camera blend stall audit.");
}

const float32 MaxReasonableBlendSec = 6.0f;

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

int32 AuditedCameras = 0;
FJsonArray StalledBlends;

for (int32 i = 0; i < Controllers.Num(); ++i)
{
	APlayerController PC = Controllers[i];
	if (PC == nullptr || PC.PlayerCameraManager == nullptr)
	{
		continue;
	}

	AuditedCameras += 1;
	FCameraBlendRuntimeSnapshot Snap = CameraDebug::GetCameraBlendSnapshot(PC.PlayerCameraManager);

	bool bBlendOverlong = (Snap.bHasPendingViewTarget && Snap.BlendTimeRemainingSec > MaxReasonableBlendSec);
	bool bPendingTargetDestroyed = (Snap.bHasPendingViewTarget && !Snap.bPendingTargetValid);
	bool bScreenStuckBlackFade = (Snap.FadeAmount >= 0.98f && !Snap.bIsFading && !PC.ActorHasTag(FName("State:InCutscene")));

	if (bBlendOverlong || bPendingTargetDestroyed || bScreenStuckBlackFade)
	{
		FJsonObject Entry;
		Entry.SetStringField("playerController", PC.GetActorNameOrLabel());
		Entry.SetStringField("currentTarget", Snap.CurrentViewTargetLabel);
		Entry.SetStringField("pendingTarget", Snap.PendingViewTargetLabel);
		Entry.SetNumberField("blendTimeRemainingSec", Snap.BlendTimeRemainingSec);
		Entry.SetNumberField("fadeAmount", Snap.FadeAmount);
		Entry.SetBoolField("blendOverlong", bBlendOverlong);
		Entry.SetBoolField("pendingTargetDestroyed", bPendingTargetDestroyed);
		Entry.SetBoolField("screenStuckBlackFade", bScreenStuckBlackFade);
		StalledBlends.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedCameras", AuditedCameras);
Report.SetNumberField("stalledBlendCount", StalledBlends.Num());
Report.SetArrayField("stalledBlends", StalledBlends);

if (StalledBlends.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Camera blend audit detected {} stalled view-target blends or black-fade locks.", StalledBlends.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Camera blend and pending view target audit passed across {} player cameras.", AuditedCameras);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
