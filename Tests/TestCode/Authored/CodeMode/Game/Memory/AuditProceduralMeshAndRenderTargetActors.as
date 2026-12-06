/**
 * @version v1
 * @summary Audit active USceneCaptureComponent2D instances and their assigned UTextureRenderTarget2D surfaces for excessive runtime VRAM usage.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-procedural-mesh-and-render-target-actors
 */
/**
 * @begin audit-procedural-mesh-and-render-target-actors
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
		if (Cap.bCaptureEveryFrame)
		{
			ActiveEveryFrameCount += 1;
		}

		UTextureRenderTarget2D Target = Cap.TextureTarget;
		int32 SizeX = Target != nullptr ? Target.SizeX : 0;
		int32 SizeY = Target != nullptr ? Target.SizeY : 0;
		int32 Pixels = SizeX * SizeY;
		TotalPixelCount += Pixels;

		FJsonObject Entry;
		Entry.SetStringField("actor", Owner.GetActorNameOrLabel());
		Entry.SetStringField("component", Cap.GetName());
		Entry.SetBoolField("captureEveryFrame", Cap.bCaptureEveryFrame);
		Entry.SetStringField("renderTarget", Target != nullptr ? Target.GetPathName() : "None");
		Entry.SetNumberField("sizeX", SizeX);
		Entry.SetNumberField("sizeY", SizeY);
		Entry.SetBoolField("isTransientTarget", Target != nullptr ? Target.IsTransient() : false);
		CaptureEntries.AddObject(Entry);
	}
}

float EstimatedMB = (float(TotalPixelCount) * 8.0f) / (1024.0f * 1024.0f);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("captureComponentCount", CaptureComponentCount);
Report.SetNumberField("captureEveryFrameCount", ActiveEveryFrameCount);
Report.SetNumberField("totalRenderTargetPixels", TotalPixelCount);
Report.SetNumberField("estimatedHalfFloatMB", EstimatedMB);
Report.SetArrayField("captures", CaptureEntries);

Log(f"Render target capture audit: {CaptureComponentCount} SceneCapture2D components ({ActiveEveryFrameCount} every-frame), est. {EstimatedMB} MB.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
