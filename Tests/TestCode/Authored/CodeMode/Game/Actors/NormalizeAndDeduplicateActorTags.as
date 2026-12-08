/**
 * @version v1
 * @summary Normalizes and deduplicates actor Tags arrays across the level by trimming whitespace and collapsing duplicate entries.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * normalize-and-deduplicate-actor-tags
 */
/**
 * @begin normalize-and-deduplicate-actor-tags
 * @summary Scans every actor's Tags array, strips leading/trailing spaces and empty tags, removes duplicates, and calls Modify before updating changed actors.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 MutatedActorCount = 0;
int32 RemovedDuplicateOrEmptyCount = 0;
FJsonArray MutatedEntries;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr || Actor.Tags.Num() == 0)
	{
		continue;
	}

	TArray<FName> CleanedTags;
	TSet<FString> SeenLower;
	bool bChanged = false;

	for (int32 TagIdx = 0; TagIdx < Actor.Tags.Num(); ++TagIdx)
	{
		FString Raw = FString::Format("{}", Actor.Tags[TagIdx]);
		FString Trimmed = Raw.TrimStartAndEnd();
		if (Trimmed.IsEmpty())
		{
			bChanged = true;
			RemovedDuplicateOrEmptyCount += 1;
			continue;
		}

		FString LowerKey = Trimmed.ToLower();
		if (SeenLower.Contains(LowerKey))
		{
			bChanged = true;
			RemovedDuplicateOrEmptyCount += 1;
			continue;
		}

		if (Trimmed != Raw)
		{
			bChanged = true;
		}

		SeenLower.Add(LowerKey);
		CleanedTags.Add(FName(Trimmed));
	}

	if (bChanged)
	{
		int32 OldCount = Actor.Tags.Num();
		Actor.Modify();
		Actor.Tags = CleanedTags;
		MutatedActorCount += 1;

		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("oldTagCount", OldCount);
		Item.SetNumberField("newTagCount", CleanedTags.Num());
		MutatedEntries.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("mutatedActorCount", MutatedActorCount);
Report.SetNumberField("removedDuplicateOrEmptyCount", RemovedDuplicateOrEmptyCount);
Report.SetArrayField("mutatedActors", MutatedEntries);

UE_LOGFMT(LogAngelscript, Log, "Normalized actor tags on {} actors; removed {} duplicate or blank tags.", MutatedActorCount, RemovedDuplicateOrEmptyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
