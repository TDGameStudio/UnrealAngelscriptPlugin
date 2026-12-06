/**
 * @version v1
 * @summary Flattens actor attachment hierarchies on selected parent actors by detaching all direct children while keeping world transforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detach-children-and-preserve-world-transforms
 */
/**
 * @begin detach-children-and-preserve-world-transforms
 * @summary Enumerates GetAttachedActors on each selected actor and calls DetachFromActor with KeepWorld rules for safe hierarchy flattening.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable.");
}

TArray<AActor> SelectedParents = ActorSubsystem.GetSelectedLevelActors();
int32 DetachedCount = 0;
int32 ParentsWithChildren = 0;
FJsonArray DetachedList;

for (int32 ParentIndex = 0; ParentIndex < SelectedParents.Num(); ++ParentIndex)
{
	AActor Parent = SelectedParents[ParentIndex];
	if (Parent == nullptr)
	{
		continue;
	}

	TArray<AActor> Children;
	Parent.GetAttachedActors(Children, true);
	if (Children.Num() == 0)
	{
		continue;
	}

	ParentsWithChildren += 1;
	for (int32 ChildIndex = 0; ChildIndex < Children.Num(); ++ChildIndex)
	{
		AActor Child = Children[ChildIndex];
		if (Child == nullptr)
		{
			continue;
		}

		Child.Modify();
		Child.DetachFromActor(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld);
		DetachedCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("child", Child.GetActorNameOrLabel());
		Entry.SetStringField("formerParent", Parent.GetActorNameOrLabel());
		DetachedList.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("selectedParents", SelectedParents.Num());
Report.SetNumberField("parentsWithChildren", ParentsWithChildren);
Report.SetNumberField("detachedChildren", DetachedCount);
Report.SetArrayField("detachedEntries", DetachedList);

Log(f"Detached {DetachedCount} child actors from {ParentsWithChildren} selected parents while preserving world transforms.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
