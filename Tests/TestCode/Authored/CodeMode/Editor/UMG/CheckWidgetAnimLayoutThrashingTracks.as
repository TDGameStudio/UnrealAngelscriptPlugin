/**
 * @version v1
 * @summary Inspect UWidgetAnimation MovieScene tracks to flag layout-thrashing slot geometry animations instead of RenderTransform tracks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-widget-anim-layout-thrashing-tracks
 */
/**
 * @begin check-widget-anim-layout-thrashing-tracks
 * @summary Scans UMovieScene property tracks inside UWidgetAnimation assets for LayoutData, Offsets, Padding, or Size animations that trigger full Slate layout passes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray LayoutThrashingTracks;
int32 ScannedTracks = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	TArray<UWidgetAnimation> Animations = WidgetBP.Animations;
	for (int32 AIdx = 0; AIdx < Animations.Num(); ++AIdx)
	{
		UWidgetAnimation Anim = Animations[AIdx];
		if (Anim == nullptr || Anim.MovieScene == nullptr)
		{
			continue;
		}

		TArray<FString> TrackPropertyPaths = UMGAudit::GetAnimationTrackPropertyPaths(Anim);
		for (int32 TIdx = 0; TIdx < TrackPropertyPaths.Num(); ++TIdx)
		{
			ScannedTracks += 1;
			FString PropPath = TrackPropertyPaths[TIdx];
			bool bCausesLayoutPass = PropPath.Contains("LayoutData")
				|| PropPath.Contains("Offsets")
				|| PropPath.Contains("Padding")
				|| PropPath.Contains("WidthOverride")
				|| PropPath.Contains("HeightOverride");

			if (bCausesLayoutPass)
			{
				FJsonObject Issue;
				Issue.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				Issue.SetStringField("animationName", Anim.GetName());
				Issue.SetStringField("propertyPath", PropPath);
				Issue.SetStringField("recommendation", "Animate RenderTransform or RenderOpacity instead of layout geometry.");
				LayoutThrashingTracks.AddObject(Issue);
			}
		}
	}
}

Report.SetNumberField("scannedAnimationTracks", ScannedTracks);
Report.SetNumberField("layoutThrashingTrackCount", LayoutThrashingTracks.Num());
Report.SetArrayField("layoutThrashingTracks", LayoutThrashingTracks);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} UWidgetAnimation tracks ({} layout-thrashing slot/geometry tracks flagged).", ScannedTracks, LayoutThrashingTracks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
