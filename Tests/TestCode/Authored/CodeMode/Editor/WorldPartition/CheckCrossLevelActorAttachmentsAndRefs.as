/**
 * @version v1
 * @summary Detects actors attached to a parent actor residing in a different ULevel, which causes broken streaming and unloading behavior.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-cross-level-actor-attachments-and-refs
 */
/**
 * @begin check-cross-level-actor-attachments-and-refs
 * @summary Compares each actor's GetOuter() level against its GetAttachParentActor()'s GetOuter() level to flag cross-level attachment violations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for cross-level attachment audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 AttachedActorCount = 0;
FJsonArray CrossLevelViolations;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Child = AllActors[Index];
	if (Child == nullptr)
	{
		continue;
	}

	AActor Parent = Child.GetAttachParentActor();
	if (Parent == nullptr)
	{
		continue;
	}

	AttachedActorCount += 1;
	UObject ChildLevel = Child.GetOuter();
	UObject ParentLevel = Parent.GetOuter();

	if (ChildLevel != ParentLevel)
	{
		FJsonObject Violation;
		Violation.SetStringField("childLabel", Child.GetActorNameOrLabel());
		Violation.SetStringField("childLevel", ChildLevel != nullptr ? ChildLevel.GetPathName() : "None");
		Violation.SetStringField("parentLabel", Parent.GetActorNameOrLabel());
		Violation.SetStringField("parentLevel", ParentLevel != nullptr ? ParentLevel.GetPathName() : "None");
		CrossLevelViolations.AddObject(Violation);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("totalActors", AllActors.Num());
Report.SetNumberField("attachedActorsChecked", AttachedActorCount);
Report.SetNumberField("crossLevelViolationCount", CrossLevelViolations.Num());
Report.SetArrayField("crossLevelViolations", CrossLevelViolations);

if (CrossLevelViolations.Num() > 0)
{
	Warning(f"Detected {CrossLevelViolations.Num()} cross-level actor attachment violations across {AttachedActorCount} attached actors.");
}
else
{
	Log(f"Checked {AttachedActorCount} attached actors with zero cross-level attachment violations.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
