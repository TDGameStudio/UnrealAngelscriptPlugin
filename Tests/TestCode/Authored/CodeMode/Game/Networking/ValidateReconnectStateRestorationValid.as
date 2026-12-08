/**
 * @version v1
 * @summary Audit AGameModeBase InactivePlayerArray reconnect matching to detect lost player state or duplicate UniqueNetId spawns.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-reconnect-state-restoration-valid
 */
/**
 * @begin validate-reconnect-state-restoration-valid
 * @summary Inspect server InactivePlayerArray entries and UniqueNetIdRepl uniqueness across active and inactive player states.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for reconnect state restoration audit.");
}

if (World.GetNetMode() == ENetMode::NM_Client)
{
	Throw("Reconnect InactivePlayerArray audit requires a server world.");
}

FReconnectPoolSnapshot Snapshot = NetDebug::GetInactivePlayerPoolSnapshot(World);

TMap<FString, int32> NetIdOccurrences;
int32 ExpiredNotCleanedCount = 0;
int32 MissingNetIdCount = 0;
FJsonArray DuplicateNetIdEntries;

for (int32 Idx = 0; Idx < Snapshot.AllPlayerStates.Num(); ++Idx)
{
	FPlayerNetIdStateEntry Entry = Snapshot.AllPlayerStates[Idx];
	if (Entry.UniqueNetIdString.IsEmpty())
	{
		MissingNetIdCount += 1;
		continue;
	}

	int32 SeenCount = NetIdOccurrences.Contains(Entry.UniqueNetIdString) ? NetIdOccurrences[Entry.UniqueNetIdString] : 0;
	NetIdOccurrences.Add(Entry.UniqueNetIdString, SeenCount + 1);

	if (Entry.bIsInactive && Entry.RemainingLifespanSeconds <= 0.0f)
	{
		ExpiredNotCleanedCount += 1;
	}
}

for (auto& __Pair : NetIdOccurrences)
{
	auto NetId = __Pair.Key;
	auto Occurrences = __Pair.Value;
	if (Occurrences > 1)
	{
		FJsonObject DupObj;
		DupObj.SetStringField("uniqueNetId", NetId);
		DupObj.SetNumberField("playerStateCount", Occurrences);
		DuplicateNetIdEntries.AddObject(DupObj);
	}
}

FJsonObject Report;
Report.SetNumberField("activePlayerStates", Snapshot.ActiveCount);
Report.SetNumberField("inactivePoolCount", Snapshot.InactivePoolCount);
Report.SetNumberField("maxInactivePlayers", Snapshot.MaxInactivePlayers);
Report.SetNumberField("missingUniqueNetIdCount", MissingNetIdCount);
Report.SetNumberField("expiredInactiveNotCleanedCount", ExpiredNotCleanedCount);
Report.SetArrayField("duplicateUniqueNetIds", DuplicateNetIdEntries);

UE_LOGFMT(LogAngelscript, Log, "Reconnect pool: active={}, inactive={}/{}, duplicates={}, expired={}.", Snapshot.ActiveCount, Snapshot.InactivePoolCount, Snapshot.MaxInactivePlayers, DuplicateNetIdEntries.Num(), ExpiredNotCleanedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
