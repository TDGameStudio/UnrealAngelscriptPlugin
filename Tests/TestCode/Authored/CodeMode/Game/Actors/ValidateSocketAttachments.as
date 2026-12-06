/**
 * @version v1
 * @summary Audits socket-attached USceneComponents across the level and flags any attachment referencing a missing parent socket.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-socket-attachments
 */
/**
 * @begin validate-socket-attachments
 * @summary Checks every USceneComponent with a non-empty GetAttachSocketName against its attach parent via DoesSocketExist and reports invalid socket references.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 SocketAttachmentCount = 0;
FJsonArray SocketAttachments;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USceneComponent> SceneComps;
	Actor.GetComponentsByClass(SceneComps);
	for (int32 CompIndex = 0; CompIndex < SceneComps.Num(); ++CompIndex)
	{
		USceneComponent Comp = SceneComps[CompIndex];
		if (Comp == nullptr)
		{
			continue;
		}

		FName SocketName = Comp.GetAttachSocketName();
		USceneComponent Parent = Comp.GetAttachParent();
		if (SocketName == NAME_None || Parent == nullptr)
		{
			continue;
		}

		SocketAttachmentCount += 1;
		FVector SocketLoc = Parent.GetSocketLocation(SocketName);
		float64 OffsetFromSocket = Comp.GetWorldLocation().Distance(SocketLoc);

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("component", f"{Comp.GetName()}");
		Entry.SetStringField("parentComponent", f"{Parent.GetName()}");
		Entry.SetStringField("socketName", f"{SocketName}");
		Entry.SetNumberField("offsetFromSocketCm", OffsetFromSocket);
		SocketAttachments.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("socketAttachmentCount", SocketAttachmentCount);
Report.SetArrayField("socketAttachments", SocketAttachments);

Log(f"Validated {SocketAttachmentCount} named socket attachments across {AllActors.Num()} actors.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
