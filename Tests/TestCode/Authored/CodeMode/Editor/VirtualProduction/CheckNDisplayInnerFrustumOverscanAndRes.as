/**
 * @version v1
 * @summary Audits UDisplayClusterICVFXCameraComponent inner frustum buffer ratios, overscan margins, and GPU assignments against frame budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:VirtualProduction
 *
 * check-n-display-inner-frustum-overscan-and-res
 */
/**
 * @begin check-n-display-inner-frustum-overscan-and-res
 * @summary Inspects ICVFX camera components in the active world to catch excessive inner frustum buffer scales, high overscan, or missing CineCamera links.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 MaxSafeBufferRatio = 1.25f;
float32 MaxSafeOverscanPercent = 15.0f;
int32 MaxInnerFrustumPixels = 4096 * 2160;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray FrustumViolations;
int32 InspectedIcvfxCameras = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !VpAudit::HasIcvfxCameraComponent(Actor))
	{
		continue;
	}

	InspectedIcvfxCameras += 1;
	float32 BufferRatio = VpAudit::GetIcvfxBufferRatio(Actor);
	float32 OverscanPct = VpAudit::GetIcvfxMaxOverscanPercent(Actor);
	int32 BufferWidth = VpAudit::GetIcvfxBufferWidth(Actor);
	int32 BufferHeight = VpAudit::GetIcvfxBufferHeight(Actor);
	bool bHasExternalCineCamera = VpAudit::HasIcvfxExternalCameraAssigned(Actor);
	int32 TotalPixels = BufferWidth * BufferHeight;

	if (BufferRatio > MaxSafeBufferRatio || OverscanPct > MaxSafeOverscanPercent || TotalPixels > MaxInnerFrustumPixels || !bHasExternalCineCamera)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("bufferRatio", BufferRatio);
		Entry.SetNumberField("overscanPercent", OverscanPct);
		Entry.SetNumberField("bufferWidth", BufferWidth);
		Entry.SetNumberField("bufferHeight", BufferHeight);
		Entry.SetBoolField("hasExternalCineCamera", bHasExternalCineCamera);
		FrustumViolations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedIcvfxCameras", InspectedIcvfxCameras);
Report.SetNumberField("violationCount", FrustumViolations.Num());
Report.SetArrayField("frustumViolations", FrustumViolations);

if (FrustumViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "ICVFX inner frustum audit flagged {} cameras exceeding resolution, overscan, or camera binding limits.", FrustumViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} ICVFX inner frustum cameras within LED stage pixel and overscan budgets.", InspectedIcvfxCameras);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
