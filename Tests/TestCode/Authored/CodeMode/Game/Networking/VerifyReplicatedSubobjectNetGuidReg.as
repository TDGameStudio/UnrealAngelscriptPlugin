/**
 * @version v1
 * @summary Verify that replicated subobjects attached to actors have valid non-zero FNetworkGUID registrations in FNetGUIDCache.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-replicated-subobject-net-guid-reg
 */
/**
 * @begin verify-replicated-subobject-net-guid-reg
 * @summary Walk replicated actors and their replicated components to verify each subobject resolves to a valid FNetworkGUID on the active NetDriver.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for subobject NetGUID verification.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 CheckedSubobjects = 0;
int32 UnregisteredCount = 0;
FJsonArray UnregisteredSubobjects;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !Actor.GetIsReplicated())
	{
		continue;
	}

	uint32 ActorGuid = NetDebug::GetObjectNetGuid(NetDriver, Actor);
	if (ActorGuid == 0)
	{
		continue;
	}

	TArray<UActorComponent> Components;
	Actor.GetComponentsByClass(Components);
	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		UActorComponent Comp = Components[CompIdx];
		if (Comp == nullptr || !Comp.GetIsReplicated())
		{
			continue;
		}

		CheckedSubobjects += 1;
		uint32 CompGuid = NetDebug::GetObjectNetGuid(NetDriver, Comp);
		if (CompGuid == 0)
		{
			UnregisteredCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("actorNetGuid", ActorGuid);
			Item.SetStringField("component", Comp.GetName().ToString());
			Item.SetStringField("componentClass", Comp.GetClass().GetName().ToString());
			UnregisteredSubobjects.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedReplicatedSubobjects", CheckedSubobjects);
Report.SetNumberField("unregisteredSubobjectCount", UnregisteredCount);
Report.SetArrayField("unregisteredSubobjects", UnregisteredSubobjects);

UE_LOGFMT(LogAngelscript, Log, "Subobject NetGUID check: verified {} replicated components, found {} without assigned FNetworkGUID.", CheckedSubobjects, UnregisteredCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
