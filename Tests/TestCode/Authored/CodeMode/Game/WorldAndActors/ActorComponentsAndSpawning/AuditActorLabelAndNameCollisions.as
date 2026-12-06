/**
 * @version v1
 * @summary Detects duplicate human-readable actor labels across the current world to prevent outliner ambiguity and broken label lookups.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-actor-label-and-name-collisions
 */
/**
 * @begin audit-actor-label-and-name-collisions
 * @summary Groups all actors by GetActorNameOrLabel and reports every label shared by two or more actors in the level.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TMap<FString, int32> LabelCounts;
for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FString Label = Actor.GetActorNameOrLabel();
	if (LabelCounts.Contains(Label))
	{
		LabelCounts[Label] = LabelCounts[Label] + 1;
	}
	else
	{
		LabelCounts.Add(Label, 1);
	}
}

FJsonArray Collisions;
int32 TotalCollidingActors = 0;
for (auto Key, auto Value : LabelCounts)
{
	if (Value > 1)
	{
		FJsonObject Item;
		Item.SetStringField("label", Key);
		Item.SetNumberField("occurrences", Value);
		Collisions.AddObject(Item);
		TotalCollidingActors += Value;
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("uniqueLabels", LabelCounts.Num());
Report.SetNumberField("collidingLabelCount", Collisions.Num());
Report.SetNumberField("totalCollidingActors", TotalCollidingActors);
Report.SetArrayField("collisions", Collisions);

Log(f"Actor label audit scanned {AllActors.Num()} actors: {Collisions.Num()} duplicate labels affecting {TotalCollidingActors} actors.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
