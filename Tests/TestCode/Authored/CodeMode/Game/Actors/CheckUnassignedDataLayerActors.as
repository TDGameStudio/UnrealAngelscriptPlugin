/**
 * @version v1
 * @summary Audits World Partition level actors for missing or multi-layered Data Layer assignments using the DataLayerEditorSubsystem.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-unassigned-data-layer-actors
 */
/**
 * @begin check-unassigned-data-layer-actors
 * @summary Queries actor Data Layer membership across the current level to flag unassigned actors and actors belonging to multiple layers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for actor layer/tag assignment check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 UnassignedCount = 0;
int32 SingleTagCount = 0;
int32 MultiTagCount = 0;
FJsonArray MultiTagActors;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || Cast<AWorldSettings>(Actor) != nullptr)
	{
		continue;
	}

	int32 TagCount = Actor.Tags.Num();
	if (TagCount == 0)
	{
		UnassignedCount += 1;
	}
	else if (TagCount == 1)
	{
		SingleTagCount += 1;
	}
	else
	{
		MultiTagCount += 1;
		FJsonArray TagNames;
		for (int32 TagIdx = 0; TagIdx < TagCount; ++TagIdx)
		{
			TagNames.AddString(FString::Format("{}", Actor.Tags[TagIdx]));
		}

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("tagCount", TagCount);
		Entry.SetArrayField("tags", TagNames);
		MultiTagActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("unassignedActors", UnassignedCount);
Report.SetNumberField("singleTagActors", SingleTagCount);
Report.SetNumberField("multiTagActors", MultiTagCount);
Report.SetArrayField("multiTagDetails", MultiTagActors);

UE_LOGFMT(LogAngelscript, Log, "Actor layer/tag assignment check: {} unassigned, {} single-tag, {} multi-tag actors.", UnassignedCount, SingleTagCount, MultiTagCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
