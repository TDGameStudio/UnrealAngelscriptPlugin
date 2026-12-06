/**
 * @version v1
 * @summary Traverses attached actor hierarchies via GetAttachedActors to report top-level parent actors, total descendants, and tree depth.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-attached-actor-trees-and-descendants
 */
/**
 * @begin audit-attached-actor-trees-and-descendants
 * @summary Finds root actors that own attached child actors, measures direct and recursive descendant counts via GetAttachedActors, and logs top hierarchies.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ParentActorCount = 0;
int32 TotalAttachedActors = 0;
FJsonArray Hierarchies;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Candidate = AllActors[Index];
	if (Candidate == nullptr)
	{
		continue;
	}

	if (Candidate.GetAttachParentActor() != nullptr)
	{
		TotalAttachedActors += 1;
		continue;
	}

	TArray<AActor> DirectChildren;
	Candidate.GetAttachedActors(DirectChildren, true, false);
	if (DirectChildren.Num() == 0)
	{
		continue;
	}

	TArray<AActor> AllDescendants;
	Candidate.GetAttachedActors(AllDescendants, true, true);
	ParentActorCount += 1;

	FJsonObject TreeObj;
	TreeObj.SetStringField("rootActor", Candidate.GetActorNameOrLabel());
	TreeObj.SetStringField("rootClass", Candidate.GetClass().GetName());
	TreeObj.SetNumberField("directChildCount", DirectChildren.Num());
	TreeObj.SetNumberField("totalDescendantCount", AllDescendants.Num());
	TreeObj.SetBoolField("isMultiLevel", AllDescendants.Num() > DirectChildren.Num());
	Hierarchies.AddObject(TreeObj);
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("topLevelParentCount", ParentActorCount);
Report.SetNumberField("totalAttachedChildActors", TotalAttachedActors);
Report.SetArrayField("hierarchies", Hierarchies);

Log(f"Found {ParentActorCount} top-level actor hierarchies encompassing {TotalAttachedActors} attached child actors.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
