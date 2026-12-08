/**
 * @version v1
 * @summary Detect unloaded ULevel instances still alive in GUObjectArray and extract their GC root reference chains.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-unreferenced-levels-still-in-memory
 */
/**
 * @begin detect-unreferenced-levels-still-in-memory
 * @summary Compares all ULevel objects in GUObjectArray against levels owned by Engine::GetAllWorlds() and traces roots for orphaned levels.
 * @topic CodeMode
 */
GCDebug::CollectGarbage(true);

TArray<UWorld> ActiveWorlds;
Engine::GetAllWorlds(ActiveWorlds);
TSet<FString> ActiveLevelPaths;

for (int32 w = 0; w < ActiveWorlds.Num(); ++w)
{
	UWorld W = ActiveWorlds[w];
	if (W == nullptr)
	{
		continue;
	}

	ULevel Persistent = W.GetPersistentLevel();
	if (Persistent != nullptr)
	{
		ActiveLevelPaths.Add(Persistent.GetPathName());
	}

	TArray<ULevelStreaming> StreamingLevels = W.GetStreamingLevels();
	for (int32 s = 0; s < StreamingLevels.Num(); ++s)
	{
		ULevelStreaming Stream = StreamingLevels[s];
		if (Stream != nullptr && Stream.GetLoadedLevel() != nullptr)
		{
			ActiveLevelPaths.Add(Stream.GetLoadedLevel().GetPathName());
		}
	}
}

int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
int32 TotalLevels = 0;
FJsonArray OrphanedLevels;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	ULevel Lvl = Cast<ULevel>(Obj);
	if (Lvl == nullptr || Lvl.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	TotalLevels += 1;
	FString LvlPath = Lvl.GetPathName();
	if (!ActiveLevelPaths.Contains(LvlPath))
	{
		TArray<FString> Chains;
		GCDebug::FindReferenceChains(Lvl, EReferenceChainSearchMode::Shortest, Chains);

		FJsonArray ChainArr;
		for (int32 c = 0; c < Chains.Num(); ++c)
		{
			ChainArr.AddString(Chains[c]);
		}

		FJsonObject Row;
		Row.SetStringField("levelPath", LvlPath);
		Row.SetBoolField("isRooted", Lvl.GetIsRooted());
		Row.SetArrayField("rootChains", ChainArr);
		OrphanedLevels.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("activeWorldLevels", ActiveLevelPaths.Num());
Report.SetNumberField("totalLevelsInMemory", TotalLevels);
Report.SetNumberField("orphanedLevelCount", OrphanedLevels.Num());
Report.SetArrayField("orphanedLevels", OrphanedLevels);

if (OrphanedLevels.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Level leak audit detected {} orphaned ULevel objects still resident in memory.", OrphanedLevels.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Level leak audit clean: all {} ULevels in GUObjectArray are attached to active worlds.", TotalLevels);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
