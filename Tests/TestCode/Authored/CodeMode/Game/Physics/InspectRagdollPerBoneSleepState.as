/**
 * @version v1
 * @summary Audits per-bone FBodyInstance sleep states on simulating skeletal ragdolls to detect partially-awake jittering limbs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * inspect-ragdoll-per-bone-sleep-state
 */
/**
 * @begin inspect-ragdoll-per-bone-sleep-state
 * @summary Iterates USkeletalMeshComponent::Bodies per bone to flag ragdolls where most bones are asleep while isolated limb bones stay awake.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for per-bone ragdoll sleep audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedRagdolls = 0;
int32 PartiallyAwakeRagdolls = 0;
FJsonArray PartialList;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelMeshes;
	Actor.GetComponentsByClass(SkelMeshes);
	for (int32 CompIdx = 0; CompIdx < SkelMeshes.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelMeshes[CompIdx];
		if (Skel == nullptr || !Skel.IsSimulatingPhysics())
		{
			continue;
		}

		AuditedRagdolls++;
		int32 TotalBones = Skel.Bodies.Num();
		int32 AwakeBones = 0;
		int32 SleepingBones = 0;

		for (int32 BodyIdx = 0; BodyIdx < TotalBones; ++BodyIdx)
		{
			FBodyInstance BoneBody = Skel.Bodies[BodyIdx];
			if (BoneBody == nullptr || !BoneBody.IsInstanceSimulatingPhysics())
			{
				continue;
			}
			if (BoneBody.IsInstanceAwake())
			{
				AwakeBones++;
			}
			else
			{
				SleepingBones++;
			}
		}

		if (AwakeBones > 0 && SleepingBones > 0)
		{
			PartiallyAwakeRagdolls++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("totalPhysicsBodies", TotalBones);
			Item.SetNumberField("awakeBodies", AwakeBones);
			Item.SetNumberField("sleepingBodies", SleepingBones);
			PartialList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedRagdolls", AuditedRagdolls);
Report.SetNumberField("partiallyAwakeRagdolls", PartiallyAwakeRagdolls);
Report.SetArrayField("partiallyAwake", PartialList);

UE_LOGFMT(LogAngelscript, Log, "Per-bone ragdoll sleep audit scanned {} ragdolls and found {} partially awake.", AuditedRagdolls, PartiallyAwakeRagdolls);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
