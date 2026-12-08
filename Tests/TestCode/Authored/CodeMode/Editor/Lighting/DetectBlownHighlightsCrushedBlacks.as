/**
 * @version v1
 * @summary Captures tagged camera bookmark viewpoints and flags blown highlights or crushed shadow blacks with corrective EV recommendations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * detect-blown-highlights-crushed-blacks
 */
/**
 * @begin detect-blown-highlights-crushed-blacks
 * @summary Moves the editor viewport camera across LightingAuditCamera actors, reads luminance buffers, and reports per-shot highlight/shadow clipping violations.
 * @topic CodeMode
 */
TArray<AActor> AuditCameras;
GetAllActorsOfClassWithTag(FName("LightingAuditCamera"), AuditCameras);

float64 MaxAllowedClipWhiteRatio = 0.04;
float64 MaxAllowedCrushBlackRatio = 0.22;

int32 ViewsAudited = 0;
int32 BlownHighlightViews = 0;
int32 CrushedBlackViews = 0;
FJsonArray ViewReports;

for (int32 CIdx = 0; CIdx < AuditCameras.Num(); ++CIdx)
{
	AActor Cam = AuditCameras[CIdx];
	if (Cam == nullptr)
	{
		continue;
	}

	ViewportCapture::SetActiveViewportCameraTransform(Cam.GetActorLocation(), Cam.GetActorRotation());
	ViewportCapture::ForceRedrawActiveViewport();

	TArray<float32> LumaSamples;
	int32 Width = 0;
	int32 Height = 0;
	bool bReadOk = ViewportCapture::ReadActiveViewportLuminance(LumaSamples, Width, Height);
	if (!bReadOk || LumaSamples.Num() == 0)
	{
		continue;
	}

	int32 WhiteCount = 0;
	int32 BlackCount = 0;
	for (int32 PIdx = 0; PIdx < LumaSamples.Num(); ++PIdx)
	{
		float64 L = float64(LumaSamples[PIdx]);
		if (L >= 0.98) WhiteCount += 1;
		else if (L <= 0.02) BlackCount += 1;
	}

	float64 WhiteRatio = float64(WhiteCount) / float64(LumaSamples.Num());
	float64 BlackRatio = float64(BlackCount) / float64(LumaSamples.Num());
	bool bBlown = WhiteRatio > MaxAllowedClipWhiteRatio;
	bool bCrushed = BlackRatio > MaxAllowedCrushBlackRatio;

	if (bBlown) BlownHighlightViews += 1;
	if (bCrushed) CrushedBlackViews += 1;

	FString ActionHint = "Pass";
	if (bBlown && bCrushed)
	{
		ActionHint = "DynamicRangeExceeded_AddFillOrSoftenContrast";
	}
	else if (bBlown)
	{
		ActionHint = "LowerEvBiasOrKeyIntensity";
	}
	else if (bCrushed)
	{
		ActionHint = "RaiseEvBiasOrSkyFill";
	}

	FJsonObject Entry;
	Entry.SetStringField("camera", Cam.GetActorNameOrLabel());
	Entry.SetNumberField("clippedWhiteRatio", WhiteRatio);
	Entry.SetNumberField("crushedBlackRatio", BlackRatio);
	Entry.SetBoolField("blownHighlights", bBlown);
	Entry.SetBoolField("crushedBlacks", bCrushed);
	Entry.SetStringField("recommendedFix", ActionHint);
	ViewReports.AddObject(Entry);
	ViewsAudited += 1;
}

if (BlownHighlightViews > 0 || CrushedBlackViews > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Multi-view exposure audit flagged {} blown-highlight views and {} crushed-black views.", BlownHighlightViews, CrushedBlackViews);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Multi-view exposure audit passed across {} camera viewpoints.", ViewsAudited);
}

FJsonObject Report;
Report.SetNumberField("viewsAudited", ViewsAudited);
Report.SetNumberField("blownHighlightViews", BlownHighlightViews);
Report.SetNumberField("crushedBlackViews", CrushedBlackViews);
Report.SetArrayField("views", ViewReports);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
