/**
 * @version v1
 * @summary Spawns a parent root actor and attaches child marker actors at local relative offsets to assemble a test rig hierarchy.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
AActor RigRoot = Actor::SpawnActor(ATargetPoint::StaticClass(), RootPos, FRotator(0.0, 30.0, 0.0));
if (RigRoot == nullptr)
{
	Throw("Failed to spawn rig root ATargetPoint.");
}
RigRoot.Tags.Add(n"TestRigRoot");

TArray<FVector> LocalOffsets;
LocalOffsets.Add(FVector(100.0, 0.0, 0.0));
LocalOffsets.Add(FVector(-100.0, 0.0, 0.0));
LocalOffsets.Add(FVector(0.0, 100.0, 0.0));
LocalOffsets.Add(FVector(0.0, 0.0, 120.0));

for (int32 Index = 0; Index < LocalOffsets.Num(); ++Index)
{
	AActor Child = Actor::SpawnActor(ATargetPoint::StaticClass(), LocalOffsets[Index], FRotator::ZeroRotator);
	if (Child == nullptr)
	{
		continue;
	}

	Child.Tags.Add(n"TestRigChild");
	Child.AttachToActor(RigRoot, NAME_None, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
}

TArray<AActor> AttachedChildren;
RigRoot.GetAttachedActors(AttachedChildren, true);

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

Log(f"Assembled rig {RigRoot.GetActorNameOrLabel()} with {AttachedChildren.Num()} attached children.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
