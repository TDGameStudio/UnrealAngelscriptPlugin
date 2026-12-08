/**
 * @version v1
 * @summary Inspects FBodyInstance weld state across attached primitive hierarchies to catch unwelded children fighting simulating parents.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * inspect-body-instance-weld-and-parent-state
 */
/**
 * @begin inspect-body-instance-weld-and-parent-state
 * @summary Walks attached UPrimitiveComponent hierarchies and reads FBodyInstance bAutoWeld and WeldParent internals to detect unwelded child conflicts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for FBodyInstance weld inspection.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AttachedPrimitives = 0;
int32 WeldedCount = 0;
int32 UnweldedConflictCount = 0;
FJsonArray Conflicts;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Child = Primitives[CompIdx];
		if (Child == nullptr)
		{
			continue;
		}

		UPrimitiveComponent ParentPrim = Cast<UPrimitiveComponent>(Child.GetAttachParent());
		if (ParentPrim == nullptr || !ParentPrim.IsSimulatingPhysics())
		{
			continue;
		}

		AttachedPrimitives++;
		FBodyInstance ChildBody = Child.GetBodyInstance();
		bool bHasWeldParent = ChildBody.GetWeldParent() != nullptr;
		if (bHasWeldParent)
		{
			WeldedCount++;
		}
		else if (Child.GetCollisionEnabled() != ECollisionEnabled::NoCollision && !Child.IsSimulatingPhysics())
		{
			UnweldedConflictCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("childComponent", FString::Format("{}", Child.GetName()));
			Item.SetStringField("parentComponent", FString::Format("{}", ParentPrim.GetName()));
			Item.SetBoolField("autoWeldEnabled", ChildBody.bAutoWeld);
			Conflicts.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("attachedToSimulatingParent", AttachedPrimitives);
Report.SetNumberField("weldedChildren", WeldedCount);
Report.SetNumberField("unweldedConflicts", UnweldedConflictCount);
Report.SetArrayField("conflicts", Conflicts);

UE_LOGFMT(LogAngelscript, Log, "Weld audit: {}/{} children welded; {} unwelded collision conflicts.", WeldedCount, AttachedPrimitives, UnweldedConflictCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
