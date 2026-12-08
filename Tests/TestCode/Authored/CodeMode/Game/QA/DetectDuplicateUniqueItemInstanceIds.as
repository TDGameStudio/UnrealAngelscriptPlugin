/**
 * @version v1
 * @summary Detect duplicate unique item instance GUIDs across all player inventories, stashes, and world pickups to catch item duplication exploits.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-duplicate-unique-item-instance-ids
 */
/**
 * @begin detect-duplicate-unique-item-instance-ids
 * @summary Collects unique item instance GUIDs from all active inventories and pickups into a flat TMap counter and flags any GUID appearing more than once.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for unique item GUID duplication audit.");
}

TArray<AActor> Containers;
GetAllActorsOfClassWithTag(FName("HasInventory"), Containers);

TMap<FString, int32> GuidOccurrences;
TMap<FString, FString> FirstOwnerByGuid;
int32 TotalInstances = 0;

for (int32 Idx = 0; Idx < Containers.Num(); ++Idx)
{
	AActor Container = Containers[Idx];
	if (Container == nullptr)
	{
		continue;
	}

	TArray<FString> InstanceGuids;
	InventoryDebug::GetUniqueItemGuids(Container, InstanceGuids);
	FString OwnerLabel = Container.GetActorNameOrLabel();

	for (int32 GIdx = 0; GIdx < InstanceGuids.Num(); ++GIdx)
	{
		FString Guid = InstanceGuids[GIdx];
		if (Guid.IsEmpty())
		{
			continue;
		}

		TotalInstances += 1;
		int32 Count = 0;
		if (GuidOccurrences.Find(Guid, Count))
		{
			GuidOccurrences.Add(Guid, Count + 1);
		}
		else
		{
			GuidOccurrences.Add(Guid, 1);
			FirstOwnerByGuid.Add(Guid, OwnerLabel);
		}
	}
}

FJsonArray Duplicates;
for (auto& __Pair : GuidOccurrences)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	if (Value > 1)
	{
		FString FirstOwner;
		FirstOwnerByGuid.Find(Key, FirstOwner);

		FJsonObject Item;
		Item.SetStringField("instanceGuid", Key);
		Item.SetNumberField("occurrenceCount", Value);
		Item.SetStringField("firstSeenOwner", FirstOwner);
		Duplicates.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalUniqueInstances", TotalInstances);
Report.SetNumberField("duplicateGuidCount", Duplicates.Num());
Report.SetBoolField("passed", Duplicates.Num() == 0);
Report.SetArrayField("duplicates", Duplicates);

UE_LOGFMT(LogAngelscript, Log, "Unique item GUID audit scanned {} item instances ({} duplicated GUIDs).", TotalInstances, Duplicates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
