/**
 * @version v1
 * @summary Audits socket-attached USceneComponents across the level and flags any attachment referencing a missing parent socket.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-socket-attachments-and-missing-sockets
 */
/**
 * @begin audit-socket-attachments-and-missing-sockets
 * @summary Checks every USceneComponent with a non-empty GetAttachSocketName against its attach parent via DoesSocketExist and reports invalid socket references.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 SocketAttachmentCount = 0;
FJsonArray MissingSockets;
FJsonArray ValidSockets;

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
		bool bExists = Parent.DoesSocketExist(SocketName);

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("component", Comp.GetName());
		Entry.SetStringField("parentComponent", Parent.GetName());
		Entry.SetStringField("socketName", f"{SocketName}");

		if (bExists)
		{
			ValidSockets.AddObject(Entry);
		}
		else
		{
			MissingSockets.AddObject(Entry);
			Warning(f"Missing socket '{SocketName}' on parent {Parent.GetName()} for {Actor.GetActorNameOrLabel()}.{Comp.GetName()}.");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("socketAttachmentCount", SocketAttachmentCount);
Report.SetNumberField("validSocketCount", ValidSockets.Num());
Report.SetNumberField("missingSocketCount", MissingSockets.Num());
Report.SetArrayField("missingSockets", MissingSockets);

Log(f"Audited {SocketAttachmentCount} socket attachments: {ValidSockets.Num()} valid, {MissingSockets.Num()} missing.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
