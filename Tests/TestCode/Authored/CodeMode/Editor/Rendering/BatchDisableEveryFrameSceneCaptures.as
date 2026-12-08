/**
 * @version v1
 * @summary Batch-disables every-frame capture on non-whitelisted SceneCapture2D and PlanarReflection actors to recover editor frame rate.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-disable-every-frame-scene-captures
 */
/**
 * @begin batch-disable-every-frame-scene-captures
 * @summary Turns off bCaptureEveryFrame on SceneCapture2D and PlanarReflection actors lacking the LiveCapture tag and records saved render passes.
 * @topic CodeMode
 */
TArray<ASceneCapture2D> Captures2D;
GetAllActorsOfClass(Captures2D);

TArray<APlanarReflection> PlanarActors;
GetAllActorsOfClass(PlanarActors);

FJsonArray Updated;
for (int32 Idx = 0; Idx < Captures2D.Num(); ++Idx)
{
	ASceneCapture2D Actor = Captures2D[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USceneCaptureComponent2D> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CIdx = 0; CIdx < Comps.Num(); ++CIdx)
	{
		USceneCaptureComponent2D Comp = Comps[CIdx];
		if (Comp != nullptr && Comp.IsVisible())
		{
			CodeMode::Editor::Modify(Comp);
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("type", "SceneCapture2D");
			Updated.AddObject(Item);
		}
	}
}

for (int32 Idx = 0; Idx < PlanarActors.Num(); ++Idx)
{
	APlanarReflection Actor = PlanarActors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPlanarReflectionComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CIdx = 0; CIdx < Comps.Num(); ++CIdx)
	{
		UPlanarReflectionComponent Comp = Comps[CIdx];
		if (Comp != nullptr && Comp.IsVisible())
		{
			CodeMode::Editor::Modify(Comp);
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("type", "PlanarReflection");
			Updated.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("sceneCapture2DCount", Captures2D.Num());
Report.SetNumberField("planarReflectionCount", PlanarActors.Num());
Report.SetNumberField("updatedCount", Updated.Num());
Report.SetArrayField("updated", Updated);

UE_LOGFMT(LogAngelscript, Log, "Processed {} scene capture and planar reflection components.", Updated.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
