/**
 * @version v1
 * @summary Audits active skeletal mesh ragdolls for awake state, bone count cost, and off-screen physics budget waste.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:PhysicsRuntime
 *
 * audit-ragdoll-skeletal-mesh-simulation-state
 */
/**
 * @begin audit-ragdoll-skeletal-mesh-simulation-state
 * @summary Scans all USkeletalMeshComponent instances simulating physics to report awake counts, render visibility, and root velocity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for ragdoll simulation state audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 SimulatingRagdolls = 0;
int32 AwakeRagdolls = 0;
int32 OffscreenAwakeRagdolls = 0;
FJsonArray RagdollList;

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

		SimulatingRagdolls++;
		bool bAwake = Skel.IsAnyRigidBodyAwake();
		bool bRecentlyRendered = Skel.WasRecentlyRendered(1.0f);
		float64 RootSpeed = Skel.GetPhysicsLinearVelocity().Size();
		int32 NumBones = Skel.GetNumBones();

		if (bAwake)
		{
			AwakeRagdolls++;
			if (!bRecentlyRendered)
			{
				OffscreenAwakeRagdolls++;
			}
		}

		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("component", f"{Skel.GetName()}");
		Item.SetBoolField("awake", bAwake);
		Item.SetBoolField("recentlyRendered", bRecentlyRendered);
		Item.SetNumberField("boneCount", NumBones);
		Item.SetNumberField("rootSpeedCmS", RootSpeed);
		RagdollList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("simulatingRagdolls", SimulatingRagdolls);
Report.SetNumberField("awakeRagdolls", AwakeRagdolls);
Report.SetNumberField("offscreenAwakeRagdolls", OffscreenAwakeRagdolls);
Report.SetArrayField("ragdolls", RagdollList);

if (OffscreenAwakeRagdolls > 0)
{
	Warning(f"Detected {OffscreenAwakeRagdolls} off-screen skeletal ragdolls still awake and burning solver CPU.");
}
else
{
	Log(f"Audited {SimulatingRagdolls} simulating ragdolls ({AwakeRagdolls} awake).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
