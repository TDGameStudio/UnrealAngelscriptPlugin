/**
 * @version v1
 * @summary Verify serialized actor GUID references inside the active USaveGame resolve cleanly to unique live actors in the persistent level.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * verify-save-actor-guid-resolution
 */
/**
 * @begin verify-save-actor-guid-resolution
 * @summary Cross-references saved actor GUID keys against live Saveable tagged world actors to detect dangling references or duplicate save GUID collisions.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for save-game actor GUID resolution audit.");
}

TArray<AActor> SaveableActors;
GetAllActorsOfClassWithTag(FName("Saveable"), SaveableActors);

TMap<FString, int32> LiveGuidCounts;
FJsonArray DuplicateLiveGuids;

for (int32 Idx = 0; Idx < SaveableActors.Num(); ++Idx)
{
	AActor Actor = SaveableActors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	FString GuidStr = CodeMode::Reflection::GetPropertyText(Actor, FName("SaveGuid"));
	if (GuidStr.IsEmpty())
	{
		continue;
	}

	int32 Count = 0;
	if (LiveGuidCounts.Find(GuidStr, Count))
	{
		LiveGuidCounts.Add(GuidStr, Count + 1);
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("duplicateGuid", GuidStr);
		DuplicateLiveGuids.AddObject(Item);
	}
	else
	{
		LiveGuidCounts.Add(GuidStr, 1);
	}
}

TArray<FString> SavedGuids;
SaveGameDebug::GetSerializedActorGuids(World, SavedGuids);

FJsonArray DanglingSavedGuids;
for (int32 SIdx = 0; SIdx < SavedGuids.Num(); ++SIdx)
{
	int32 LiveCount = 0;
	if (!LiveGuidCounts.Find(SavedGuids[SIdx], LiveCount))
	{
		DanglingSavedGuids.AddString(SavedGuids[SIdx]);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("liveSaveableActorCount", SaveableActors.Num());
Report.SetNumberField("savedGuidCount", SavedGuids.Num());
Report.SetNumberField("duplicateLiveGuidCount", DuplicateLiveGuids.Num());
Report.SetNumberField("danglingSavedGuidCount", DanglingSavedGuids.Num());
Report.SetBoolField("passed", DuplicateLiveGuids.Num() == 0 && DanglingSavedGuids.Num() == 0);
Report.SetArrayField("duplicateLiveGuids", DuplicateLiveGuids);
Report.SetArrayField("danglingSavedGuids", DanglingSavedGuids);

UE_LOGFMT(LogAngelscript, Log, "SaveGame GUID audit checked {} saved GUIDs against {} live actors ({} dangling, {} duplicate).", SavedGuids.Num(), SaveableActors.Num(), DanglingSavedGuids.Num(), DuplicateLiveGuids.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
