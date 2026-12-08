/**
 * @version v1
 * @summary Detects duplicate human-readable actor labels across the current world to prevent outliner ambiguity and broken label lookups.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-actor-label-name-collisions
 */
/**
 * @begin check-actor-label-name-collisions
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
TArray<FString> LabelCountsKeys;
LabelCounts.GetKeys(LabelCountsKeys);
for (int32 KeyIdx = 0; KeyIdx < LabelCountsKeys.Num(); ++KeyIdx)
{
	FString Key = LabelCountsKeys[KeyIdx];
	int32 Value = LabelCounts[Key];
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

UE_LOGFMT(LogAngelscript, Log, "Actor label audit scanned {} actors: {} duplicate labels affecting {} actors.", AllActors.Num(), Collisions.Num(), TotalCollidingActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
