/**
 * @version v1
 * @summary Batch-disables every-frame capture on non-whitelisted SceneCapture2D and PlanarReflection actors to recover editor frame rate.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * batch-disable-every-frame-scene-captures
 */
/**
 * @begin batch-disable-every-frame-scene-captures
 * @summary Turns off bCaptureEveryFrame on SceneCapture2D and PlanarReflection actors lacking the LiveCapture tag and records saved render passes.
 * @topic CodeMode
 */
TArray<ASceneCapture2D> Capture2DActors;
GetAllActorsOfClass(Capture2DActors);

TArray<APlanarReflection> PlanarActors;
GetAllActorsOfClass(PlanarActors);

int32 Disabled2DCount = 0;
int32 DisabledPlanarCount = 0;
int32 PreservedWhitelistedCount = 0;
FJsonArray ModifiedActors;

for (int32 Index = 0; Index < Capture2DActors.Num(); ++Index)
{
	ASceneCapture2D Actor = Capture2DActors[Index];
	if (Actor == nullptr || Actor.CaptureComponent2D == nullptr)
	{
		continue;
	}
	if (!Actor.CaptureComponent2D.bCaptureEveryFrame)
	{
		continue;
	}
	if (Actor.ActorHasTag(n"LiveCapture"))
	{
		PreservedWhitelistedCount += 1;
		continue;
	}

	Actor.Modify();
	Actor.CaptureComponent2D.Modify();
	Actor.CaptureComponent2D.bCaptureEveryFrame = false;
	Disabled2DCount += 1;
	ModifiedActors.AddString(Actor.GetActorNameOrLabel());
}

for (int32 Index = 0; Index < PlanarActors.Num(); ++Index)
{
	APlanarReflection Actor = PlanarActors[Index];
	if (Actor == nullptr || Actor.PlanarReflectionComponent == nullptr)
	{
		continue;
	}
	if (!Actor.PlanarReflectionComponent.bCaptureEveryFrame)
	{
		continue;
	}
	if (Actor.ActorHasTag(n"LiveCapture"))
	{
		PreservedWhitelistedCount += 1;
		continue;
	}

	Actor.Modify();
	Actor.PlanarReflectionComponent.Modify();
	Actor.PlanarReflectionComponent.bCaptureEveryFrame = false;
	DisabledPlanarCount += 1;
	ModifiedActors.AddString(Actor.GetActorNameOrLabel());
}

int32 TotalPassesSaved = Disabled2DCount + DisabledPlanarCount;
Log(f"Disabled every-frame capture on {Disabled2DCount} SceneCapture2D and {DisabledPlanarCount} PlanarReflection actors ({PreservedWhitelistedCount} LiveCapture preserved).");

FJsonObject Report;
Report.SetNumberField("disabledSceneCapture2DCount", Disabled2DCount);
Report.SetNumberField("disabledPlanarReflectionCount", DisabledPlanarCount);
Report.SetNumberField("preservedWhitelistedCount", PreservedWhitelistedCount);
Report.SetNumberField("estimatedScenePassesSavedPerFrame", TotalPassesSaved);
Report.SetArrayField("modifiedActors", ModifiedActors);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
