/**
 * @version v1
 * @summary Flattens actor attachment hierarchies on selected parent actors by detaching all direct children while keeping world transforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detach-children-and-preserve-world-transforms
 */
/**
 * @begin detach-children-and-preserve-world-transforms
 * @summary Enumerates GetAttachedActors on each selected actor and calls DetachFromActor with KeepWorld rules for safe hierarchy flattening.
 * @topic CodeMode
 */

TArray<AActor> SelectedParents = CodeMode::Editor::GetSelectedActors();
TArray<AActor> AllWorldActors;
GetAllActorsOfClass(AllWorldActors);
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
	for (int32 CandidateIdx = 0; CandidateIdx < AllWorldActors.Num(); ++CandidateIdx)
	{
		AActor Candidate = AllWorldActors[CandidateIdx];
		if (Candidate != nullptr && Candidate.GetAttachParentActor() == Parent)
		{
			Children.Add(Candidate);
		}
	}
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

		USceneComponent ChildRoot = Child.GetRootComponent();
		if (ChildRoot != nullptr)
		{
			Child.Modify();
			ChildRoot.DetachFromComponent(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, true);
			DetachedCount += 1;

			FJsonObject Entry;
			Entry.SetStringField("child", Child.GetActorNameOrLabel());
			Entry.SetStringField("formerParent", Parent.GetActorNameOrLabel());
			DetachedList.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("selectedParents", SelectedParents.Num());
Report.SetNumberField("parentsWithChildren", ParentsWithChildren);
Report.SetNumberField("detachedChildren", DetachedCount);
Report.SetArrayField("detachedEntries", DetachedList);

UE_LOGFMT(LogAngelscript, Log, "Detached {} child actors from {} selected parents while preserving world transforms.", DetachedCount, ParentsWithChildren);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
