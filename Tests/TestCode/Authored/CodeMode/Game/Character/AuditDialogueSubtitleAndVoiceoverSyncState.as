/**
 * @version v1
 * @summary Cross-checks active dialogue voiceover AudioComponents against visible subtitle widgets to detect silent lines or lingering subtitles.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:Audio
 * @topic Cap:UMG
 *
 * audit-dialogue-subtitle-and-voiceover-sync-state
 */
/**
 * @begin audit-dialogue-subtitle-and-voiceover-sync-state
 * @summary Compares playing DialogueVO-tagged UAudioComponents with visible Subtitle-named UUserWidgets to catch subtitle/audio desync during or after conversations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dialogue subtitle and voiceover sync audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 PlayingDialogueVoCount = 0;
FJsonArray PlayingVoList;
for (int32 i = 0; i < Actors.Num(); ++i)
{
	AActor Actor = Actors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UAudioComponent> AudioComps;
	Actor.GetComponentsByClass(AudioComps);
	for (int32 c = 0; c < AudioComps.Num(); ++c)
	{
		UAudioComponent Audio = AudioComps[c];
		if (Audio == nullptr)
		{
			continue;
		}
		bool bIsDialogueAudio = Audio.ComponentHasTag(n"DialogueVO") || Audio.GetName().Contains("Dialogue") || Audio.GetName().Contains("Voice");
		if (bIsDialogueAudio && Audio.IsPlaying())
		{
			PlayingDialogueVoCount += 1;
			FJsonObject VoEntry;
			VoEntry.SetStringField("actor", Actor.GetActorNameOrLabel());
			VoEntry.SetStringField("component", Audio.GetName());
			PlayingVoList.AddObject(VoEntry);
		}
	}
}

TArray<UUserWidget> Widgets;
WidgetLayout::GetAllWidgetsOfClass(World, UUserWidget::StaticClass(), Widgets, false);

int32 VisibleSubtitleWidgetCount = 0;
FJsonArray VisibleSubtitles;
for (int32 w = 0; w < Widgets.Num(); ++w)
{
	UUserWidget Widget = Widgets[w];
	if (Widget == nullptr)
	{
		continue;
	}
	FString ClassName = Widget.GetClass().GetName();
	if (ClassName.Contains("Subtitle") || ClassName.Contains("DialogueLine"))
	{
		ESlateVisibility Vis = Widget.GetVisibility();
		if (Vis == ESlateVisibility::Visible || Vis == ESlateVisibility::HitTestInvisible || Vis == ESlateVisibility::SelfHitTestInvisible)
		{
			VisibleSubtitleWidgetCount += 1;
			VisibleSubtitles.AddString(Widget.GetName());
		}
	}
}

bool bLingeringSubtitleWithoutVo = (VisibleSubtitleWidgetCount > 0 && PlayingDialogueVoCount == 0);
bool bPlayingVoWithoutSubtitle = (PlayingDialogueVoCount > 0 && VisibleSubtitleWidgetCount == 0);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("playingDialogueVoCount", PlayingDialogueVoCount);
Report.SetNumberField("visibleSubtitleWidgetCount", VisibleSubtitleWidgetCount);
Report.SetBoolField("lingeringSubtitleWithoutVo", bLingeringSubtitleWithoutVo);
Report.SetBoolField("playingVoWithoutSubtitle", bPlayingVoWithoutSubtitle);
Report.SetArrayField("playingVo", PlayingVoList);
Report.SetArrayField("visibleSubtitles", VisibleSubtitles);

if (bLingeringSubtitleWithoutVo || bPlayingVoWithoutSubtitle)
{
	Warning(f"Dialogue subtitle/VO sync mismatch: playingVO={PlayingDialogueVoCount}, visibleSubtitles={VisibleSubtitleWidgetCount}.");
}
else
{
	Log(f"Dialogue subtitle and VO sync audit clean (playingVO={PlayingDialogueVoCount}, visibleSubtitles={VisibleSubtitleWidgetCount}).");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
