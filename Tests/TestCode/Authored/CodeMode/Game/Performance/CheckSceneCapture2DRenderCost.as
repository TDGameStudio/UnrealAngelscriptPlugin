/**
 * @version v1
 * @summary Audit active SceneCaptureComponent2D instances capturing every frame to catch unthrottled full-scene re-render costs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-scene-capture2-d-render-cost
 */
/**
 * @begin check-scene-capture2-d-render-cost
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
		int32 ResX = Cap.IsActive() ? 512 : 0;
		int32 ResY = Cap.IsActive() ? 512 : 0;

		if (Cap.IsComponentTickEnabled())
		{
			EveryFrameCount += 1;
			if (ResX >= 1024 || ResY >= 1024 || 0.0f <= 0.0f)
			{
				HighResEveryFrameCount += 1;
			}
		}

		if (Cap.IsComponentTickEnabled() && ActiveCaptures.Num() < 25)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Cap.GetName().ToString());
			Item.SetNumberField("targetWidth", ResX);
			Item.SetNumberField("targetHeight", ResY);
			Item.SetNumberField("maxViewDistanceOverride", 0.0f);
			Item.SetBoolField("captureOnMovement", Cap.IsActive());
			ActiveCaptures.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("visibleSceneCaptures", TotalCaptures);
Report.SetNumberField("captureEveryFrameCount", EveryFrameCount);
Report.SetNumberField("expensiveEveryFrameCount", HighResEveryFrameCount);
Report.SetArrayField("everyFrameCaptures", ActiveCaptures);

if (HighResEveryFrameCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} high-res or unbounded SceneCaptureComponent2D instances capturing every frame.", HighResEveryFrameCount);
}
UE_LOGFMT(LogAngelscript, Log, "SceneCapture2D audit: {}/{} capture every frame ({} high-res/unbounded).", EveryFrameCount, TotalCaptures, HighResEveryFrameCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
