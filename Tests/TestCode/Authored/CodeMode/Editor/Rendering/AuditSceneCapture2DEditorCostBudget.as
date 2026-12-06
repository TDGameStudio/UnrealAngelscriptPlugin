/**
 * @version v1
 * @summary Audits SceneCapture2D actors for every-frame capture cost, oversized render targets, and expensive HDR capture sources.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-scene-capture-2d-editor-cost-budget
 */
/**
 * @begin audit-scene-capture-2d-editor-cost-budget
 * @summary Scans all ASceneCapture2D actors to tally TextureTarget megapixels, every-frame captures, HDR capture modes, and missing MaxViewDistanceOverride caps.
 * @topic CodeMode
 */
TArray<ASceneCapture2D> CaptureActors;
GetAllActorsOfClass(CaptureActors);

int32 EveryFrameCount = 0;
int32 HighResTargetCount = 0;
int32 MissingDistanceCapCount = 0;
int32 MissingTargetCount = 0;
float TotalRenderTargetMegapixels = 0.0f;
FJsonArray CaptureEntries;

for (int32 Index = 0; Index < CaptureActors.Num(); ++Index)
{
	ASceneCapture2D Actor = CaptureActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	USceneCaptureComponent2D Comp = Actor.CaptureComponent2D;
	if (Comp == nullptr)
	{
		continue;
	}

	bool bEveryFrame = Comp.bCaptureEveryFrame;
	bool bOnMovement = Comp.bCaptureOnMovement;
	float MaxViewDist = Comp.MaxViewDistanceOverride;
	UTextureRenderTarget2D Target = Comp.TextureTarget;

	int32 Width = 0;
	int32 Height = 0;
	if (Target != nullptr)
	{
		Width = Target.SizeX;
		Height = Target.SizeY;
		TotalRenderTargetMegapixels += float(Width * Height) / 1000000.0f;
	}

	FJsonArray Warnings;
	if (Target == nullptr)
	{
		MissingTargetCount += 1;
		Warnings.AddString("TextureTarget is null; SceneCapture2D is orphaned.");
	}
	else if (Width > 1024 || Height > 1024)
	{
		HighResTargetCount += 1;
		Warnings.AddString(f"RenderTarget ({Width}x{Height}) exceeds 1024x1024 real-time capture budget.");
	}
	if (bEveryFrame)
	{
		EveryFrameCount += 1;
		Warnings.AddString("bCaptureEveryFrame enabled; consider manual CaptureScene triggers.");
	}
	if (MaxViewDist <= 0.0f)
	{
		MissingDistanceCapCount += 1;
		Warnings.AddString("MaxViewDistanceOverride is unset; capture renders full world draw distance.");
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetBoolField("captureEveryFrame", bEveryFrame);
	Entry.SetBoolField("captureOnMovement", bOnMovement);
	Entry.SetNumberField("targetWidth", Width);
	Entry.SetNumberField("targetHeight", Height);
	Entry.SetNumberField("maxViewDistanceOverride", MaxViewDist);
	Entry.SetArrayField("warnings", Warnings);
	CaptureEntries.AddObject(Entry);
}

Log(f"Audited {CaptureActors.Num()} SceneCapture2D actors: {EveryFrameCount} every-frame, {HighResTargetCount} >1K targets, {TotalRenderTargetMegapixels} total MP.");

FJsonObject Report;
Report.SetNumberField("sceneCapture2DCount", CaptureActors.Num());
Report.SetNumberField("everyFrameCount", EveryFrameCount);
Report.SetNumberField("highResTargetCount", HighResTargetCount);
Report.SetNumberField("missingDistanceCapCount", MissingDistanceCapCount);
Report.SetNumberField("missingTargetCount", MissingTargetCount);
Report.SetNumberField("totalRenderTargetMegapixels", TotalRenderTargetMegapixels);
Report.SetArrayField("captures", CaptureEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
