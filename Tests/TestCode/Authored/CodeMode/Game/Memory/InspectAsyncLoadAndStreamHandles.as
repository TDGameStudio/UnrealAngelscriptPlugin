/**
 * @version v1
 * @summary Audit active FStreamableManager handles and AsyncLoading objects in GUObjectArray to detect unreleased async load memory pins.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-async-load-and-stream-handles
 */
/**
 * @begin inspect-async-load-and-stream-handles
 * @summary Counts objects with Async or AsyncLoading internal flags and queries active FStreamableManager handle counts and retained asset paths.
 * @topic CodeMode
 */
int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
int32 AsyncFlagObjects = 0;
int32 AsyncLoadingObjects = 0;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr)
	{
		continue;
	}

	if (GUObjectArray::IsAsync(Idx))
	{
		AsyncFlagObjects += 1;
	}
	if (GUObjectArray::IsAsyncLoading(Idx))
	{
		AsyncLoadingObjects += 1;
	}
}

TArray<FString> ActiveHandleDebugNames;
TArray<int32> ActiveHandleAssetCounts;
MemoryDebug::GetActiveStreamableHandles(ActiveHandleDebugNames, ActiveHandleAssetCounts);

FJsonArray HandleEntries;
int32 TotalPinnedAssets = 0;
for (int32 h = 0; h < ActiveHandleDebugNames.Num(); ++h)
{
	int32 AssetCount = h < ActiveHandleAssetCounts.Num() ? ActiveHandleAssetCounts[h] : 0;
	TotalPinnedAssets += AssetCount;

	if (HandleEntries.Num() < 40)
	{
		FJsonObject Row;
		Row.SetStringField("handleName", ActiveHandleDebugNames[h]);
		Row.SetNumberField("pinnedAssetCount", AssetCount);
		HandleEntries.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("asyncFlagObjects", AsyncFlagObjects);
Report.SetNumberField("asyncLoadingObjects", AsyncLoadingObjects);
Report.SetNumberField("activeStreamableHandles", ActiveHandleDebugNames.Num());
Report.SetNumberField("totalPinnedAssets", TotalPinnedAssets);
Report.SetArrayField("handles", HandleEntries);

UE_LOGFMT(LogAngelscript, Log, "Async/Streamable audit: {} active handles pinning {} assets ({} async-loading objects).", ActiveHandleDebugNames.Num(), TotalPinnedAssets, AsyncLoadingObjects);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
