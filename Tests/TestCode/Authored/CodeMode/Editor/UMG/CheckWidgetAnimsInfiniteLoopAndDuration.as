/**
 * @version v1
 * @summary Audit UWidgetAnimation assets inside UWidgetBlueprint for zero-length sequences, excessive durations, and missing MovieScene data.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-widget-anims-infinite-loop-and-duration
 */
/**
 * @begin check-widget-anims-infinite-loop-and-duration
 * @summary Inspects UWidgetBlueprint::Animations to flag zero-duration animations, excessively long timelines, and empty MovieScene tracks.
 * @topic CodeMode
 */
const float32 MaxRecommendedSeconds = 10.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray DurationIssues;
FJsonArray EmptyAnimations;
int32 TotalAnimations = 0;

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
		if (Anim == nullptr)
		{
			continue;
		}

		TotalAnimations += 1;
		float32 StartTime = Anim.GetStartTime();
		float32 EndTime = Anim.GetEndTime();
		float32 Duration = EndTime - StartTime;

		if (Anim.MovieScene == nullptr || Duration <= 0.0001f)
		{
			FJsonObject EmptyItem;
			EmptyItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			EmptyItem.SetStringField("animationName", Anim.GetName());
			EmptyItem.SetNumberField("duration", Duration);
			EmptyItem.SetBoolField("missingMovieScene", Anim.MovieScene == nullptr);
			EmptyAnimations.AddObject(EmptyItem);
		}
		else if (Duration > MaxRecommendedSeconds)
		{
			FJsonObject LongItem;
			LongItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			LongItem.SetStringField("animationName", Anim.GetName());
			LongItem.SetNumberField("durationSeconds", Duration);
			DurationIssues.AddObject(LongItem);
		}
	}
}

Report.SetNumberField("totalAnimations", TotalAnimations);
Report.SetNumberField("emptyAnimationCount", EmptyAnimations.Num());
Report.SetArrayField("emptyAnimations", EmptyAnimations);
Report.SetNumberField("excessiveDurationCount", DurationIssues.Num());
Report.SetArrayField("excessiveDurations", DurationIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UWidgetAnimation entries ({} empty/zero-length, {} exceeding {}s).", TotalAnimations, EmptyAnimations.Num(), DurationIssues.Num(), MaxRecommendedSeconds);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
