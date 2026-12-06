/**
 * @version v1
 * @summary Audits SceneCaptureCube actors for expensive six-face every-frame updates and oversized cubemap render targets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-scene-capture-cube-render-target-budget
 */
/**
 * @begin audit-scene-capture-cube-render-target-budget
 * @summary Inspects all ASceneCaptureCube actors to flag live six-face every-frame cubemap captures and render targets above 512px per face.
 * @topic CodeMode
 */
TArray<ASceneCaptureCube> CubeCaptures;
GetAllActorsOfClass(CubeCaptures);

int32 LiveEveryFrameCubes = 0;
int32 OversizedCubeTargets = 0;
int32 MissingCubeTargets = 0;
FJsonArray CubeEntries;

for (int32 Index = 0; Index < CubeCaptures.Num(); ++Index)
{
	ASceneCaptureCube CubeActor = CubeCaptures[Index];
	if (CubeActor == nullptr || CubeActor.IsHidden())
	{
		continue;
	}

	USceneCaptureComponentCube Comp = CubeActor.CaptureComponentCube;
	if (Comp == nullptr)
	{
		continue;
	}

	bool bEveryFrame = Comp.bCaptureEveryFrame;
	UTextureRenderTargetCube CubeTarget = Comp.TextureTarget;
	int32 FaceSize = CubeTarget != nullptr ? CubeTarget.SizeX : 0;

	FJsonArray Warnings;
	if (bEveryFrame)
	{
		LiveEveryFrameCubes += 1;
		Warnings.AddString("bCaptureEveryFrame renders 6 full scene views every frame (severe GPU cost).");
	}
	if (CubeTarget == nullptr)
	{
		MissingCubeTargets += 1;
		Warnings.AddString("TextureTarget is null on SceneCaptureCube.");
	}
	else if (FaceSize > 512)
	{
		OversizedCubeTargets += 1;
		Warnings.AddString(f"Cubemap face size ({FaceSize}px) exceeds 512px budget across 6 faces.");
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", CubeActor.GetActorNameOrLabel());
	Entry.SetBoolField("captureEveryFrame", bEveryFrame);
	Entry.SetNumberField("faceSizePx", FaceSize);
	Entry.SetArrayField("warnings", Warnings);
	CubeEntries.AddObject(Entry);
}

if (LiveEveryFrameCubes > 0)
{
	Warning(f"Found {LiveEveryFrameCubes} SceneCaptureCube actors capturing all 6 faces every frame.");
}
else
{
	Log(f"Audited {CubeCaptures.Num()} SceneCaptureCube actors with zero live every-frame cubemaps.");
}

FJsonObject Report;
Report.SetNumberField("sceneCaptureCubeCount", CubeCaptures.Num());
Report.SetNumberField("liveEveryFrameCubes", LiveEveryFrameCubes);
Report.SetNumberField("oversizedCubeTargets", OversizedCubeTargets);
Report.SetNumberField("missingCubeTargets", MissingCubeTargets);
Report.SetArrayField("captures", CubeEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
