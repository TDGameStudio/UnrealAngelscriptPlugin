/**
 * @version v1
 * @summary Audits FBodyInstance DOF lock flags and rigid-body hit notification flags to catch redundant hit-event callback spam.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * check-body-instance-lock-flags
 */
/**
 * @begin check-body-instance-lock-flags
 * @summary Scans simulating FBodyInstance structs for fully-locked 6-DOF bodies still simulating and excessive bNotifyRigidBodyCollision callback budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for FBodyInstance DOF and hit-notify audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedBodies = 0;
int32 FullyLockedSimulating = 0;
int32 HitNotifyEnabledCount = 0;
FJsonArray LockedList;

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
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		AuditedBodies++;
		FBodyInstance Body = Prim.GetBodyInstance();
		if (Body.bNotifyRigidBodyCollision)
		{
			HitNotifyEnabledCount++;
		}

		bool bAllTransLocked = Body.bLockXTranslation && Body.bLockYTranslation && Body.bLockZTranslation;
		bool bAllRotLocked = Body.bLockXRotation && Body.bLockYRotation && Body.bLockZRotation;
		if (bAllTransLocked && bAllRotLocked)
		{
			FullyLockedSimulating++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetBoolField("notifyHitEvents", Body.bNotifyRigidBodyCollision);
			LockedList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedBodies", AuditedBodies);
Report.SetNumberField("fullyLockedSimulating", FullyLockedSimulating);
Report.SetNumberField("hitNotifyEnabledCount", HitNotifyEnabledCount);
Report.SetArrayField("fullyLockedBodies", LockedList);

UE_LOGFMT(LogAngelscript, Log, "FBodyInstance lock/notify audit: {} fully-locked simulating bodies, {} generating hit notifications.", FullyLockedSimulating, HitNotifyEnabledCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
