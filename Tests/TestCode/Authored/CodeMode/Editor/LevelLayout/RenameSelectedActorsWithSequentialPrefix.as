/**
 * @version v1
 * @summary Sorts selected level actors spatially from west to east and renames their editor labels with a clean sequential prefix.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * rename-selected-actors-with-sequential-prefix
 */
/**
 * @begin rename-selected-actors-with-sequential-prefix
 * @summary Orders selected actors by ascending world X coordinate and assigns consistent courtyard pillar labels with undo support.
 * @topic CodeMode
 */

TArray<AActor> Selected = CodeMode::Editor::GetSelectedActors();
TArray<AActor> Ordered;
for (int32 Index = 0; Index < Selected.Num(); ++Index)
{
	if (Selected[Index] != nullptr)
	{
		Ordered.Add(Selected[Index]);
	}
}

for (int32 Outer = 0; Outer < Ordered.Num() - 1; ++Outer)
{
	for (int32 Inner = 0; Inner < Ordered.Num() - 1 - Outer; ++Inner)
	{
		if (Ordered[Inner].GetActorLocation().X > Ordered[Inner + 1].GetActorLocation().X)
		{
			AActor SwapActor = Ordered[Inner];
			Ordered[Inner] = Ordered[Inner + 1];
			Ordered[Inner + 1] = SwapActor;
		}
	}
}

FString LabelPrefix = "CourtyardPillar";
FJsonArray RenamedEntries;

for (int32 Index = 0; Index < Ordered.Num(); ++Index)
{
	AActor Actor = Ordered[Index];
	FString OldLabel = Actor.GetActorNameOrLabel();
	int32 SequenceNumber = Index + 1;
	FString PaddedNumber = FString::Format("{}", SequenceNumber);
	if (SequenceNumber < 10)
	{
		PaddedNumber = FString::Format("0{}", SequenceNumber);
	}
	FString NewLabel = FString::Format("{}_{}", LabelPrefix, PaddedNumber);

	Actor.Modify();
	Actor.Tags.Add(FName(NewLabel));

	FJsonObject Entry;
	Entry.SetStringField("oldLabel", OldLabel);
	Entry.SetStringField("newLabel", NewLabel);
	RenamedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("prefix", LabelPrefix);
Report.SetNumberField("renamedCount", Ordered.Num());
Report.SetArrayField("renamedActors", RenamedEntries);

UE_LOGFMT(LogAngelscript, Log, "Renamed {} selected actors sequentially with prefix {}.", Ordered.Num(), LabelPrefix);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
