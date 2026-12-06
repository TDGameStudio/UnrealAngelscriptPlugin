/**
 * @version v1
 * @summary Detaches all child actors from tagged container roots while preserving their exact world-space transforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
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

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 DetachedCount = 0;
FJsonArray DetachedList;

for (int32 Idx = 0; Idx < Containers.Num(); ++Idx)
{
	AActor Container = Containers[Idx];
	if (Container == nullptr)
	{
		continue;
	}

	for (int32 ChildIdx = 0; ChildIdx < AllActors.Num(); ++ChildIdx)
	{
		AActor Child = AllActors[ChildIdx];
		if (Child == nullptr || Child.GetAttachParentActor() != Container)
		{
			continue;
		}

		USceneComponent ChildRoot = Child.GetRootComponent();
		if (ChildRoot != nullptr)
		{
			ChildRoot.DetachFromComponent(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, true);
			DetachedCount += 1;

			FJsonObject Item;
			Item.SetStringField("child", Child.GetActorNameOrLabel());
			Item.SetStringField("formerParent", Container.GetActorNameOrLabel());
			DetachedList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("containerCount", Containers.Num());
Report.SetNumberField("detachedChildCount", DetachedCount);
Report.SetArrayField("detachedChildren", DetachedList);

Log(f"Flattened {Containers.Num()} FlattenContainer actors and detached {DetachedCount} child actors.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
