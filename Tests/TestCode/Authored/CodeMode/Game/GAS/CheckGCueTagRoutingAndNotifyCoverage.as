/**
 * @version v1
 * @summary Audits registered GameplayCue tags against UGameplayCueManager cue sets to detect cue tags with no bound GameplayCueNotify handler.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameplayTags
 * @topic Cap:RuntimeDeepDebug
 *
 * check-g-cue-tag-routing-and-notify-coverage
 */
/**
 * @begin check-g-cue-tag-routing-and-notify-coverage
 * @summary Cross-references all GameplayCue.* tags in UGameplayTagsManager against UGameplayCueManager notify bindings to flag unhandled cues.
 * @topic CodeMode
 */
TArray<FName> CueTags;
GameplayTagsDebug::GetChildTagsOf(FName("GameplayCue"), CueTags);

FJsonArray UnhandledCueTags;
FJsonArray MultiHandlerCueTags;
int32 HandledCount = 0;

for (int32 i = 0; i < CueTags.Num(); ++i)
{
	FName CueTag = CueTags[i];
	TArray<FString> BoundNotifyPaths;
	GASDebug::GetGameplayCueNotifyHandlers(CueTag, BoundNotifyPaths);

	if (BoundNotifyPaths.Num() == 0)
	{
		UnhandledCueTags.AddString(CueTag.ToString());
	}
	else
	{
		HandledCount++;
		if (BoundNotifyPaths.Num() > 1)
		{
			FJsonObject Multi;
			Multi.SetStringField("cueTag", CueTag.ToString());
			Multi.SetNumberField("handlerCount", BoundNotifyPaths.Num());
			FJsonArray HandlersJson;
			for (int32 h = 0; h < BoundNotifyPaths.Num(); ++h)
			{
				HandlersJson.AddString(BoundNotifyPaths[h]);
			}
			Multi.SetArrayField("handlers", HandlersJson);
			MultiHandlerCueTags.AddObject(Multi);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalGameplayCueTags", CueTags.Num());
Report.SetNumberField("handledCueTagCount", HandledCount);
Report.SetNumberField("unhandledCueTagCount", UnhandledCueTags.Num());
Report.SetNumberField("multiHandlerCueTagCount", MultiHandlerCueTags.Num());
Report.SetArrayField("unhandledCueTags", UnhandledCueTags);
Report.SetArrayField("multiHandlerCueTags", MultiHandlerCueTags);

UE_LOGFMT(LogAngelscript, Log, "GameplayCue routing audit: {} GameplayCue tags; {} handled, {} unhandled, {} with multiple handlers.", CueTags.Num(), HandledCount, UnhandledCueTags.Num(), MultiHandlerCueTags.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
