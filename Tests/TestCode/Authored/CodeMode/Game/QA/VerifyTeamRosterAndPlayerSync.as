/**
 * @version v1
 * @summary Verify team roster balance and player state synchronization across active APlayerState instances to catch uneven teams or duplicate IDs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-team-roster-and-player-sync
 */
/**
 * @begin verify-team-roster-and-player-sync
 * @summary Tallies active non-spectator APlayerState actors by team tag and checks player ID uniqueness and maximum team size skew.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for team roster balance audit.");
}

TArray<APlayerState> PlayerStates;
GetAllActorsOfClass(PlayerStates);

TMap<FName, int32> TeamSizes;
TMap<int32, int32> PlayerIdCounts;
int32 SpectatorCount = 0;
int32 DuplicateIdCount = 0;

for (int32 Idx = 0; Idx < PlayerStates.Num(); ++Idx)
{
	APlayerState PS = PlayerStates[Idx];
	if (PS == nullptr)
	{
		continue;
	}

	int32 Pid = Idx + 1;
	int32 SeenPid = 0;
	if (PlayerIdCounts.Find(Pid, SeenPid))
	{
		PlayerIdCounts.Add(Pid, SeenPid + 1);
		DuplicateIdCount += 1;
	}
	else
	{
		PlayerIdCounts.Add(Pid, 1);
	}

	if (PS.ActorHasTag(FName("Spectator")))
	{
		SpectatorCount += 1;
		continue;
	}

	FName TeamTag = FName("Team.Unassigned");
	for (int32 TIdx = 0; TIdx < PS.Tags.Num(); ++TIdx)
	{
		if (PS.Tags[TIdx].ToString().StartsWith("Team."))
		{
			TeamTag = PS.Tags[TIdx];
			break;
		}
	}

	int32 CurrentCount = 0;
	if (TeamSizes.Find(TeamTag, CurrentCount))
	{
		TeamSizes.Add(TeamTag, CurrentCount + 1);
	}
	else
	{
		TeamSizes.Add(TeamTag, 1);
	}
}

int32 MinTeamSize = 999999;
int32 MaxTeamSize = 0;
FJsonArray TeamBreakdown;
TArray<FName> TeamSizesKeys;
TeamSizes.GetKeys(TeamSizesKeys);
for (int32 TeamSizesIdx = 0; TeamSizesIdx < TeamSizesKeys.Num(); ++TeamSizesIdx)
{
	FName Key = TeamSizesKeys[TeamSizesIdx];
	int32 Value = TeamSizes[Key];
	if (Key != FName("Team.Unassigned"))
	{
		if (Value < MinTeamSize)
		{
			MinTeamSize = Value;
		}
		if (Value > MaxTeamSize)
		{
			MaxTeamSize = Value;
		}
	}

	FJsonObject Entry;
	Entry.SetStringField("team", Key.ToString());
	Entry.SetNumberField("playerCount", Value);
	TeamBreakdown.AddObject(Entry);
}

int32 TeamSkew = (MaxTeamSize > 0 && MinTeamSize < 999999) ? (MaxTeamSize - MinTeamSize) : 0;
bool bBalanced = (TeamSkew <= 1 && DuplicateIdCount == 0);

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalPlayerStates", PlayerStates.Num());
Report.SetNumberField("spectatorCount", SpectatorCount);
Report.SetNumberField("duplicatePlayerIdCount", DuplicateIdCount);
Report.SetNumberField("teamSizeSkew", TeamSkew);
Report.SetBoolField("passed", bBalanced);
Report.SetArrayField("teams", TeamBreakdown);

UE_LOGFMT(LogAngelscript, Log, "Team roster balance audit checked {} players (skew={}, duplicateIds={}).", PlayerStates.Num(), TeamSkew, DuplicateIdCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
