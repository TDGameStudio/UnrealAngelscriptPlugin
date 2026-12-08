/**
 * @version v1
 * @summary Detect leaked PIE or Game UWorld instances surviving teardown by cross-checking GUObjectArray against Engine::GetAllWorlds().
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-pie-teardown-world-leaks
 */
/**
 * @begin detect-pie-teardown-world-leaks
 * @summary Runs full GC, collects active UWorlds from Engine::GetAllWorlds(), finds zombie UWorlds in GUObjectArray, and traces their GC roots.
 * @topic CodeMode
 */
GCDebug::CollectGarbage(true);

TArray<UWorld> ActiveWorlds;
Engine::GetAllWorlds(ActiveWorlds);
TSet<FString> ActiveWorldPaths;
for (int32 w = 0; w < ActiveWorlds.Num(); ++w)
{
	if (ActiveWorlds[w] != nullptr)
	{
		ActiveWorldPaths.Add(ActiveWorlds[w].GetPathName());
	}
}

int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
FJsonArray LeakedWorlds;
int32 TotalUWorldsInMemory = 0;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	UWorld WorldObj = Cast<UWorld>(Obj);
	if (WorldObj == nullptr || WorldObj.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	TotalUWorldsInMemory += 1;
	FString WorldPath = WorldObj.GetPathName();
	if (!ActiveWorldPaths.Contains(WorldPath))
	{
		TArray<FString> RootChains;
		GCDebug::FindReferenceChains(WorldObj, EReferenceChainSearchMode::Shortest, RootChains);

		FJsonArray ChainStrings;
		for (int32 c = 0; c < RootChains.Num(); ++c)
		{
			ChainStrings.AddString(RootChains[c]);
		}

		FJsonObject LeakEntry;
		LeakEntry.SetStringField("worldName", WorldObj.GetName());
		LeakEntry.SetStringField("worldPath", WorldPath);
		LeakEntry.SetBoolField("isRooted", WorldObj.GetIsRooted());
		LeakEntry.SetArrayField("rootChains", ChainStrings);
		LeakedWorlds.AddObject(LeakEntry);
	}
}

FJsonObject Report;
Report.SetNumberField("activeWorldCount", ActiveWorlds.Num());
Report.SetNumberField("totalUWorldsInGUObjectArray", TotalUWorldsInMemory);
Report.SetNumberField("leakedWorldCount", LeakedWorlds.Num());
Report.SetArrayField("leakedWorlds", LeakedWorlds);

if (LeakedWorlds.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "PIE/World leak detected: {} zombie UWorld objects survived GC outside Engine::GetAllWorlds().", LeakedWorlds.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "World teardown audit clean: all {} UWorlds in memory belong to Engine::GetAllWorlds().", TotalUWorldsInMemory);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
