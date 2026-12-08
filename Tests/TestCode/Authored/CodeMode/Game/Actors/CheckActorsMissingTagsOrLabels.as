/**
 * @version v1
 * @summary Audits gameplay marker actors such as PlayerStarts and TargetPoints for missing tags, empty PlayerStartTags, or duplicate spawn tags.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-actors-missing-tags-or-labels
 */
/**
 * @begin check-actors-missing-tags-or-labels
 * @summary Validates APlayerStart and ATargetPoint actors in the level for empty or colliding spawn tags and untagged encounter waypoints.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for gameplay marker tag check.");
}

TArray<APlayerStart> PlayerStarts;
GetAllActorsOfClass(PlayerStarts);

TMap<FString, int32> SpawnTagFrequency;
int32 UntaggedPlayerStarts = 0;
FJsonArray PlayerStartIssues;

for (int32 Idx = 0; Idx < PlayerStarts.Num(); ++Idx)
{
	APlayerStart Start = PlayerStarts[Idx];
	if (Start == nullptr)
	{
		continue;
	}

	if (Start.Tags.Num() == 0)
	{
		UntaggedPlayerStarts += 1;
		FJsonObject Issue;
		Issue.SetStringField("actor", Start.GetActorNameOrLabel());
		Issue.SetStringField("issue", "untagged-player-start");
		PlayerStartIssues.AddObject(Issue);
	}
	else
	{
		FString TagText = FString::Format("{}", Start.Tags[0]);
		int32 Prev = 0;
		SpawnTagFrequency.Find(TagText, Prev);
		SpawnTagFrequency.Add(TagText, Prev + 1);
	}
}

FJsonArray DuplicateSpawnTags;
TArray<FString> SpawnTagFrequencyKeys;
SpawnTagFrequency.GetKeys(SpawnTagFrequencyKeys);
for (int32 KeyIdx = 0; KeyIdx < SpawnTagFrequencyKeys.Num(); ++KeyIdx)
{
	FString Key = SpawnTagFrequencyKeys[KeyIdx];
	int32 Value = SpawnTagFrequency[Key];
	if (Value > 1)
	{
		FJsonObject Dup;
		Dup.SetStringField("tag", Key);
		Dup.SetNumberField("occurrences", Value);
		DuplicateSpawnTags.AddObject(Dup);
	}
}

TArray<ATargetPoint> TargetPoints;
GetAllActorsOfClass(TargetPoints);

int32 UntaggedTargetPoints = 0;
FJsonArray UntaggedTargets;
for (int32 Idx = 0; Idx < TargetPoints.Num(); ++Idx)
{
	ATargetPoint Point = TargetPoints[Idx];
	if (Point == nullptr)
	{
		continue;
	}

	if (Point.Tags.Num() == 0)
	{
		UntaggedTargetPoints += 1;
		UntaggedTargets.AddString(Point.GetActorNameOrLabel());
	}
}

FJsonObject Report;
Report.SetNumberField("playerStartCount", PlayerStarts.Num());
Report.SetNumberField("untaggedPlayerStarts", UntaggedPlayerStarts);
Report.SetArrayField("duplicateSpawnTags", DuplicateSpawnTags);
Report.SetArrayField("playerStartIssues", PlayerStartIssues);
Report.SetNumberField("targetPointCount", TargetPoints.Num());
Report.SetNumberField("untaggedTargetPoints", UntaggedTargetPoints);
Report.SetArrayField("untaggedTargets", UntaggedTargets);

UE_LOGFMT(LogAngelscript, Log, "Gameplay marker check: {} untagged PlayerStarts, {} duplicate spawn tags, {} untagged TargetPoints.", UntaggedPlayerStarts, DuplicateSpawnTags.Num(), UntaggedTargetPoints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
