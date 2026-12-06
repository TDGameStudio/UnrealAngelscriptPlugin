/**
 * @version v1
 * @summary Audit active SceneCaptureComponent2D instances capturing every frame to catch unthrottled full-scene re-render costs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-scene-capture2d-runtime-per-frame-render-cost
 */
/**
 * @begin audit-scene-capture2d-runtime-per-frame-render-cost
 * @summary Scans live USceneCaptureComponent2D components in UWorld for bCaptureEveryFrame enabled, target resolution, and view distance limits.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for SceneCapture2D runtime cost audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalCaptures = 0;
int32 EveryFrameCount = 0;
int32 HighResEveryFrameCount = 0;
FJsonArray ActiveCaptures;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<USceneCaptureComponent2D> Captures;
	Actor.GetComponentsByClass(Captures);
	for (int32 CompIdx = 0; CompIdx < Captures.Num(); ++CompIdx)
	{
		USceneCaptureComponent2D Cap = Captures[CompIdx];
		if (Cap == nullptr || !Cap.IsVisible())
		{
			continue;
		}

		TotalCaptures += 1;
		int32 ResX = Cap.TextureTarget != nullptr ? Cap.TextureTarget.SizeX : 0;
		int32 ResY = Cap.TextureTarget != nullptr ? Cap.TextureTarget.SizeY : 0;

		if (Cap.bCaptureEveryFrame)
		{
			EveryFrameCount += 1;
			if (ResX >= 1024 || ResY >= 1024 || Cap.MaxViewDistanceOverride <= 0.0f)
			{
				HighResEveryFrameCount += 1;
			}
		}

		if (Cap.bCaptureEveryFrame && ActiveCaptures.Num() < 25)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Cap.GetName());
			Item.SetNumberField("targetWidth", ResX);
			Item.SetNumberField("targetHeight", ResY);
			Item.SetNumberField("maxViewDistanceOverride", Cap.MaxViewDistanceOverride);
			Item.SetBoolField("captureOnMovement", Cap.bCaptureOnMovement);
			ActiveCaptures.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("visibleSceneCaptures", TotalCaptures);
Report.SetNumberField("captureEveryFrameCount", EveryFrameCount);
Report.SetNumberField("expensiveEveryFrameCount", HighResEveryFrameCount);
Report.SetArrayField("everyFrameCaptures", ActiveCaptures);

if (HighResEveryFrameCount > 0)
{
	Warning(f"Found {HighResEveryFrameCount} high-res or unbounded SceneCaptureComponent2D instances capturing every frame.");
}
Log(f"SceneCapture2D audit: {EveryFrameCount}/{TotalCaptures} capture every frame ({HighResEveryFrameCount} high-res/unbounded).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
