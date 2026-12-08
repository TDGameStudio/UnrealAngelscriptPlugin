/**
 * @version v1
 * @summary Verifies squad leader presence, uniqueness, and follower tether distances across tagged AI squad actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:AI
 *
 * check-ai-squad-orphaned-followers
 */
/**
 * @begin check-ai-squad-orphaned-followers
 * @summary Groups pawn actors by Squad:* tags to detect leaderless squads, duplicate leaders in one squad, or followers stranded far from their squad leader.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI squad leader hierarchy audit.");
}

const float32 MaxFollowerCohesionCm = 4500.0f;

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

TMap<FString, int32> SquadLeaderCounts;
TMap<FString, int32> SquadMemberCounts;
TMap<FString, FVector> SquadLeaderLocations;
TArray<APawn> FollowerPawns;
TArray<FString> FollowerSquadIds;

for (int32 i = 0; i < Pawns.Num(); ++i)
{
	APawn Pawn = Pawns[i];
	if (Pawn == nullptr)
	{
		continue;
	}

	FString SquadId = "";
	bool bIsLeader = false;
	for (int32 t = 0; t < Pawn.Tags.Num(); ++t)
	{
		FString TagStr = Pawn.Tags[t].ToString();
		if (TagStr.StartsWith("Squad:"))
		{
			SquadId = TagStr;
		}
		else if (TagStr == "SquadLeader")
		{
			bIsLeader = true;
		}
	}

	if (SquadId.IsEmpty())
	{
		continue;
	}

	int32 MemCount = SquadMemberCounts.Contains(SquadId) ? SquadMemberCounts[SquadId] + 1 : 1;
	SquadMemberCounts.Add(SquadId, MemCount);

	if (bIsLeader)
	{
		int32 LeaderCount = SquadLeaderCounts.Contains(SquadId) ? SquadLeaderCounts[SquadId] + 1 : 1;
		SquadLeaderCounts.Add(SquadId, LeaderCount);
		SquadLeaderLocations.Add(SquadId, Pawn.GetActorLocation());
	}
	else
	{
		FollowerPawns.Add(Pawn);
		FollowerSquadIds.Add(SquadId);
	}
}

FJsonArray Issues;
TArray<FString> SquadKeys;
SquadMemberCounts.GetKeys(SquadKeys);
for (int32 sk = 0; sk < SquadKeys.Num(); ++sk)
{
	FString SquadKey = SquadKeys[sk];
	int32 MemberCount = SquadMemberCounts[SquadKey];
	int32 Leaders = SquadLeaderCounts.Contains(SquadKey) ? SquadLeaderCounts[SquadKey] : 0;
	if (Leaders == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("type", "LeaderlessSquad");
		Entry.SetStringField("squad", SquadKey);
		Entry.SetNumberField("memberCount", MemberCount);
		Issues.AddObject(Entry);
	}
	else if (Leaders > 1)
	{
		FJsonObject Entry;
		Entry.SetStringField("type", "DuplicateSquadLeader");
		Entry.SetStringField("squad", SquadKey);
		Entry.SetNumberField("leaderCount", Leaders);
		Issues.AddObject(Entry);
	}
}

for (int32 f = 0; f < FollowerPawns.Num(); ++f)
{
	FString SquadId = FollowerSquadIds[f];
	if (!SquadLeaderLocations.Contains(SquadId))
	{
		continue;
	}
	float32 DistCm = FollowerPawns[f].GetActorLocation().Distance(SquadLeaderLocations[SquadId]);
	if (DistCm > MaxFollowerCohesionCm)
	{
		FJsonObject Entry;
		Entry.SetStringField("type", "StrandedFollower");
		Entry.SetStringField("squad", SquadId);
		Entry.SetStringField("follower", FollowerPawns[f].GetActorNameOrLabel());
		Entry.SetNumberField("distanceToLeaderCm", DistCm);
		Issues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("squadCount", SquadMemberCounts.Num());
Report.SetNumberField("followerCount", FollowerPawns.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI squad leader audit found {} hierarchy or cohesion issues across {} squads.", Issues.Num(), SquadMemberCounts.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI squad leader audit passed across {} squads.", SquadMemberCounts.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
