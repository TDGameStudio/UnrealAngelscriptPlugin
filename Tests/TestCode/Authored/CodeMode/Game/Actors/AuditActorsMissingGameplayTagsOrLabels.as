/**
 * @version v1
 * @summary Audits gameplay marker actors such as PlayerStarts and TargetPoints for missing tags, empty PlayerStartTags, or duplicate spawn tags.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-actors-missing-gameplay-tags-or-labels
 */
/**
 * @begin audit-actors-missing-gameplay-tags-or-labels
 * @summary Validates APlayerStart and ATargetPoint actors in the level for empty or colliding spawn tags and untagged encounter waypoints.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for gameplay marker tag audit.");
}

TArray<APlayerStart> PlayerStarts;
GetAllActorsOfClass(PlayerStarts);

TMap<FString, int32> SpawnTagFrequency;
int32 EmptyPlayerStartTags = 0;
FJsonArray PlayerStartIssues;

for (int32 Idx = 0; Idx < PlayerStarts.Num(); ++Idx)
{
	APlayerStart Start = PlayerStarts[Idx];
	if (Start == nullptr)
	{
		continue;
	}

	if (Start.PlayerStartTag.IsNone())
	{
		EmptyPlayerStartTags += 1;
		FJsonObject Issue;
		Issue.SetStringField("actor", Start.GetActorNameOrLabel());
		Issue.SetStringField("issue", "empty-player-start-tag");
		PlayerStartIssues.AddObject(Issue);
	}
	else
	{
		FString TagText = f"{Start.PlayerStartTag}";
		int32 Prev = 0;
		SpawnTagFrequency.Find(TagText, Prev);
		SpawnTagFrequency.Add(TagText, Prev + 1);
	}
}

FJsonArray DuplicateSpawnTags;
for (auto Key, auto Value : SpawnTagFrequency)
{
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
Report.SetNumberField("emptyPlayerStartTags", EmptyPlayerStartTags);
Report.SetArrayField("duplicateSpawnTags", DuplicateSpawnTags);
Report.SetArrayField("playerStartIssues", PlayerStartIssues);
Report.SetNumberField("targetPointCount", TargetPoints.Num());
Report.SetNumberField("untaggedTargetPoints", UntaggedTargetPoints);
Report.SetArrayField("untaggedTargets", UntaggedTargets);

Log(f"Gameplay marker audit: {EmptyPlayerStartTags} empty PlayerStartTags, {DuplicateSpawnTags.Num()} duplicate spawn tags, {UntaggedTargetPoints} untagged TargetPoints.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
