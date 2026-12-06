/**
 * @version v1
 * @summary Detaches all child actors from tagged container roots while preserving their exact world-space transforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detach-and-flatten-child-actor-hierarchy
 */
/**
 * @begin detach-and-flatten-child-actor-hierarchy
 * @summary Finds actors tagged FlattenContainer, enumerates direct children via GetAttachedActors, and detaches each child with KeepWorld rules.
 * @topic CodeMode
 */
TArray<AActor> Containers;
GetAllActorsOfClassWithTag(n"FlattenContainer", Containers);

int32 DetachedCount = 0;
FJsonArray DetachedEntries;

for (int32 Index = 0; Index < Containers.Num(); ++Index)
{
	AActor Container = Containers[Index];
	if (Container == nullptr)
	{
		continue;
	}

	TArray<AActor> Children;
	Container.GetAttachedActors(Children, true, false);
	for (int32 ChildIdx = 0; ChildIdx < Children.Num(); ++ChildIdx)
	{
		AActor Child = Children[ChildIdx];
		if (Child == nullptr)
		{
			continue;
		}

		FVector BeforeLoc = Child.GetActorLocation();
		Child.Modify();
		Child.DetachFromActor(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld);
		FVector AfterLoc = Child.GetActorLocation();
		DetachedCount += 1;

		FJsonObject Item;
		Item.SetStringField("childActor", Child.GetActorNameOrLabel());
		Item.SetStringField("formerParent", Container.GetActorNameOrLabel());
		Item.SetNumberField("worldDriftCm", FVector::Dist(BeforeLoc, AfterLoc));
		DetachedEntries.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("containerCount", Containers.Num());
Report.SetNumberField("detachedChildCount", DetachedCount);
Report.SetArrayField("detachedChildren", DetachedEntries);

Log(f"Flattened {Containers.Num()} tagged containers by detaching {DetachedCount} child actors in world space.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
