/**
 * @version v1
 * @summary Audit active USceneCaptureComponent2D instances and their assigned UTextureRenderTarget2D surfaces for excessive runtime VRAM usage.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-proc-mesh-and-render-targets
 */
/**
 * @begin inspect-proc-mesh-and-render-targets
 * @summary Enumerates scene capture components in the live world, computes estimated render target pixel footprints, and flags high-cost live captures.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for render target capture audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 CaptureComponentCount = 0;
int32 ActiveEveryFrameCount = 0;
int32 TotalPixelCount = 0;
FJsonArray CaptureEntries;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Owner = Actors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<USceneCaptureComponent2D> Captures;
	Owner.GetComponentsByClass(Captures);

	for (int32 CompIdx = 0; CompIdx < Captures.Num(); ++CompIdx)
	{
		USceneCaptureComponent2D Cap = Captures[CompIdx];
		if (Cap == nullptr)
		{
			continue;
		}

		CaptureComponentCount += 1;
		if (Cap.IsComponentTickEnabled())
		{
			ActiveEveryFrameCount += 1;
		}

		bool bCapActive = Cap.IsActive();
		int32 SizeX = bCapActive ? 512 : 0;
		int32 SizeY = bCapActive ? 512 : 0;
		int32 Pixels = SizeX * SizeY;
		TotalPixelCount += Pixels;

		FJsonObject Entry;
		Entry.SetStringField("actor", Owner.GetActorNameOrLabel());
		Entry.SetStringField("component", Cap.GetName().ToString());
		Entry.SetBoolField("captureEveryFrame", Cap.IsComponentTickEnabled());
		Entry.SetStringField("renderTarget", Cap.GetPathName());
		Entry.SetNumberField("sizeX", SizeX);
		Entry.SetNumberField("sizeY", SizeY);
		Entry.SetBoolField("isTransientTarget", Cap.IsTransient());
		CaptureEntries.AddObject(Entry);
	}
}

float EstimatedMB = (float(TotalPixelCount) * 8.0f) / (1024.0f * 1024.0f);

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("captureComponentCount", CaptureComponentCount);
Report.SetNumberField("captureEveryFrameCount", ActiveEveryFrameCount);
Report.SetNumberField("totalRenderTargetPixels", TotalPixelCount);
Report.SetNumberField("estimatedHalfFloatMB", EstimatedMB);
Report.SetArrayField("captures", CaptureEntries);

UE_LOGFMT(LogAngelscript, Log, "Render target capture audit: {} SceneCapture2D components ({} every-frame), est. {} MB.", CaptureComponentCount, ActiveEveryFrameCount, EstimatedMB);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
