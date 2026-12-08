/**
 * @version v1
 * @summary Spawns a parent root actor and attaches child marker actors at local relative offsets to assemble a test rig hierarchy.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-actor-and-attach-child-rig-hierarchy
 */
/**
 * @begin spawn-actor-and-attach-child-rig-hierarchy
 * @summary Creates a parent ATargetPoint rig root, spawns four child markers attached with KeepRelativeTransform, verifies GetAttachedActors, and reports hierarchy transforms.
 * @topic CodeMode
 */
FVector RootPos(100.0, 200.0, 150.0);
AActor RigRoot = SpawnActor(ATargetPoint::StaticClass(), RootPos, FRotator(0.0, 30.0, 0.0));
if (RigRoot == nullptr)
{
	Throw("Failed to spawn rig root ATargetPoint.");
}
RigRoot.Tags.Add(FName("TestRigRoot"));

TArray<FVector> LocalOffsets;
LocalOffsets.Add(FVector(100.0, 0.0, 0.0));
LocalOffsets.Add(FVector(-100.0, 0.0, 0.0));
LocalOffsets.Add(FVector(0.0, 100.0, 0.0));
LocalOffsets.Add(FVector(0.0, 0.0, 120.0));

for (int32 Index = 0; Index < LocalOffsets.Num(); ++Index)
{
	AActor Child = SpawnActor(ATargetPoint::StaticClass(), LocalOffsets[Index], FRotator::ZeroRotator);
	if (Child == nullptr)
	{
		continue;
	}

	Child.Tags.Add(FName("TestRigChild"));
	if (Child.GetRootComponent() != nullptr && RigRoot.GetRootComponent() != nullptr) { Child.GetRootComponent().AttachToComponent(RigRoot.GetRootComponent(), NAME_None, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false); }
}

TArray<AActor> AttachedChildren;
TArray<AActor> WorldActors;
GetAllActorsOfClass(WorldActors);
for (int32 WIdx = 0; WIdx < WorldActors.Num(); ++WIdx) { if (WorldActors[WIdx] != nullptr && WorldActors[WIdx].GetAttachParentActor() == RigRoot) { AttachedChildren.Add(WorldActors[WIdx]); } }

FJsonArray ChildrenJson;
for (int32 Index = 0; Index < AttachedChildren.Num(); ++Index)
{
	AActor Child = AttachedChildren[Index];
	if (Child == nullptr)
	{
		continue;
	}

	FVector WorldLoc = Child.GetActorLocation();
	FJsonObject ChildObj;
	ChildObj.SetStringField("actor", Child.GetActorNameOrLabel());
	ChildObj.SetNumberField("worldX", WorldLoc.X);
	ChildObj.SetNumberField("worldY", WorldLoc.Y);
	ChildObj.SetNumberField("worldZ", WorldLoc.Z);
	ChildrenJson.AddObject(ChildObj);
}

FJsonObject Report;
Report.SetStringField("rigRoot", RigRoot.GetActorNameOrLabel());
Report.SetNumberField("attachedChildCount", AttachedChildren.Num());
Report.SetArrayField("children", ChildrenJson);

UE_LOGFMT(LogAngelscript, Log, "Assembled rig {} with {} attached children.", RigRoot.GetActorNameOrLabel(), AttachedChildren.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
