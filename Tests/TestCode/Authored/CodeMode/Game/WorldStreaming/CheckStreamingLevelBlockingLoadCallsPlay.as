/**
 * @version v1
 * @summary Audits active runtime ULevelStreaming instances for synchronous blocking load or unload flags that cause gameplay hitches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LevelStreaming
 *
 * check-streaming-level-blocking-load-calls-play
 */
/**
 * @begin check-streaming-level-blocking-load-calls-play
 * @summary Inspects bShouldBlockOnLoad and bShouldBlockOnUnload on runtime ULevelStreaming entries via LevelStreamingDebug to flag hitch hazards.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for blocking sublevel flag audit.");
}

TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
int32 BlockingLoadCount = 0;
int32 BlockingUnloadCount = 0;
FJsonArray FlaggedSublevels;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr)
	{
		continue;
	}

	bool bBlockOnLoad = false;
	bool bBlockOnUnload = false;
	int32 StreamingPriority = 0;
	LevelStreamingDebug::GetBlockingFlags(Sublevel, bBlockOnLoad, bBlockOnUnload, StreamingPriority);

	if (bBlockOnLoad)
	{
		BlockingLoadCount += 1;
	}
	if (bBlockOnUnload)
	{
		BlockingUnloadCount += 1;
	}

	if (bBlockOnLoad || bBlockOnUnload)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", FString::Format("{}", Sublevel.GetWorldAssetPackageFName()));
		Item.SetBoolField("shouldBlockOnLoad", bBlockOnLoad);
		Item.SetBoolField("shouldBlockOnUnload", bBlockOnUnload);
		Item.SetNumberField("streamingPriority", StreamingPriority);
		Item.SetBoolField("isCurrentlyLoaded", Sublevel.IsLevelLoaded());
		FlaggedSublevels.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalSublevels", StreamingLevels.Num());
Report.SetNumberField("blockingLoadCount", BlockingLoadCount);
Report.SetNumberField("blockingUnloadCount", BlockingUnloadCount);
Report.SetArrayField("flaggedSublevels", FlaggedSublevels);

UE_LOGFMT(LogAngelscript, Log, "Blocking sublevel audit: {} block-on-load and {} block-on-unload sublevels found.", BlockingLoadCount, BlockingUnloadCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
