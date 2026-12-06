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
		Item.SetStringField("packageName", f"{Sublevel.GetWorldAssetPackageFName()}");
		Item.SetNumberField("unloadPendingSeconds", UnloadPendingSeconds);
		Item.SetNumberField("referencerCount", ReferencerChains.Num());
		Item.SetArrayField("referencerChains", ChainsJson);
		LeakedSublevels.AddObject(Item);
		Warning(f"Unloaded sublevel {Sublevel.GetWorldAssetPackageFName()} still retained after {UnloadPendingSeconds}s with {ReferencerChains.Num()} referencers.");
	}
}

FJsonObject Report;
Report.SetNumberField("unloadRequestedCount", UnloadRequestedCount);
Report.SetNumberField("leakedSublevelCount", LeakedSublevelCount);
Report.SetArrayField("leakedSublevels", LeakedSublevels);

Log(f"Sublevel unload cleanup audit: {LeakedSublevelCount} of {UnloadRequestedCount} unloaded sublevels show lingering retention.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
