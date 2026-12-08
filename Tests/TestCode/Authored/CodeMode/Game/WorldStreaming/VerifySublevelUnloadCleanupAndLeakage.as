/**
 * @version v1
 * @summary Verifies that runtime sublevels marked for unload do not leak ULevel objects due to lingering strong GC references.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LevelStreaming
 *
 * verify-sublevel-unload-cleanup-and-leakage
 */
/**
 * @begin verify-sublevel-unload-cleanup-and-leakage
 * @summary Inspects ULevelStreaming entries requested unloaded and traces lingering GC referencers via LevelStreamingDebug.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for sublevel unload cleanup verification.");
}

TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
int32 UnloadRequestedCount = 0;
int32 LeakedSublevelCount = 0;
FJsonArray LeakedSublevels;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr || Sublevel.ShouldBeLoaded())
	{
		continue;
	}

	UnloadRequestedCount += 1;
	ULevel LoadedLevel = Sublevel.GetLoadedLevel();
	if (LoadedLevel == nullptr)
	{
		continue;
	}

	TArray<FString> ReferencerChains;
	float32 UnloadPendingSeconds = 0.0f;
	LevelStreamingDebug::GetPendingUnloadReferences(Sublevel, UnloadPendingSeconds, ReferencerChains);

	if (UnloadPendingSeconds > 5.0f || ReferencerChains.Num() > 0)
	{
		LeakedSublevelCount += 1;
		FJsonArray ChainsJson;
		for (int32 RefIdx = 0; RefIdx < ReferencerChains.Num(); ++RefIdx)
		{
			ChainsJson.AddString(ReferencerChains[RefIdx]);
		}

		FJsonObject Item;
		Item.SetStringField("packageName", FString::Format("{}", Sublevel.GetWorldAssetPackageFName()));
		Item.SetNumberField("unloadPendingSeconds", UnloadPendingSeconds);
		Item.SetNumberField("referencerCount", ReferencerChains.Num());
		Item.SetArrayField("referencerChains", ChainsJson);
		LeakedSublevels.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Unloaded sublevel {} still retained after {}s with {} referencers.", Sublevel.GetWorldAssetPackageFName(), UnloadPendingSeconds, ReferencerChains.Num());
	}
}

FJsonObject Report;
Report.SetNumberField("unloadRequestedCount", UnloadRequestedCount);
Report.SetNumberField("leakedSublevelCount", LeakedSublevelCount);
Report.SetArrayField("leakedSublevels", LeakedSublevels);

UE_LOGFMT(LogAngelscript, Log, "Sublevel unload cleanup audit: {} of {} unloaded sublevels show lingering retention.", LeakedSublevelCount, UnloadRequestedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
