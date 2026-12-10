/**
 * @summary Scan actor registered subobject lists for stale or pending-kill subobject handles wasting replication cycles.
 * @topic CodeMode, GameTest, Game, Networking, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
 */

/**
 * @begin detect-rep-subobject-pending-kill-leaks
 * @summary Inspect FSubObjectRegistry weak pointers on replicated actors to detect invalid or unremoved destroyed subobjects.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for stale replicated subobject scan.");
}

TArray<FStaleSubObjectEntry> StaleEntries = NetDebug::FindStaleRegisteredSubObjects(World);

TMap<FString, int32> StaleByActorClass;
FJsonArray LeakedDetails;

for (int32 SIdx = 0; SIdx < StaleEntries.Num(); ++SIdx)
{
	FStaleSubObjectEntry Entry = StaleEntries[SIdx];
	int32 Prev = StaleByActorClass.Contains(Entry.OwnerActorClass) ? StaleByActorClass[Entry.OwnerActorClass] : 0;
	StaleByActorClass.Add(Entry.OwnerActorClass, Prev + 1);

	FJsonObject Obj;
	Obj.SetStringField("ownerActor", Entry.OwnerActorName);
	Obj.SetStringField("ownerClass", Entry.OwnerActorClass);
	Obj.SetStringField("subObjectPath", Entry.LastKnownSubObjectPath);
	Obj.SetBoolField("isGarbage", Entry.bIsGarbage);
	Obj.SetBoolField("isNullWeakPtr", Entry.bIsNullWeakPtr);
	Obj.SetNumberField("registrySlotIndex", Entry.RegistrySlotIndex);
	LeakedDetails.AddObject(Obj);
}

FJsonObject ClassCounts;
for (auto& __Pair : StaleByActorClass)
{
	auto ClsName = __Pair.Key;
	auto LeakCnt = __Pair.Value;
	ClassCounts.SetNumberField(ClsName, LeakCnt);
}

FJsonObject Report;
Report.SetNumberField("staleSubObjectCount", StaleEntries.Num());
Report.SetObjectField("staleByOwnerClass", ClassCounts);
Report.SetArrayField("staleEntries", LeakedDetails);

if (StaleEntries.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} stale or pending-kill subobjects still registered in actor subobject lists.", StaleEntries.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All registered replicated subobject handles are valid and live.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
