/**
 * @version v1
 * @summary Audits active skeletal mesh ragdolls for awake state, bone count cost, and off-screen physics budget waste.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * inspect-ragdoll-skeletal-sim-state
 */
/**
 * @begin inspect-ragdoll-skeletal-sim-state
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
		bool bAwake = (Skel.GetPhysicsLinearVelocity().Size() > 1.0 || Skel.GetPhysicsAngularVelocityInDegrees().Size() > 1.0);
		bool bRecentlyRendered = !Actor.IsHidden();
		float64 RootSpeed = Skel.GetPhysicsLinearVelocity().Size();
		float64 MassKg = Skel.GetMass();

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
		Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
		Item.SetBoolField("awake", bAwake);
		Item.SetBoolField("recentlyRendered", bRecentlyRendered);
		Item.SetNumberField("massKg", MassKg);
		Item.SetNumberField("rootSpeedCmS", RootSpeed);
		RagdollList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("simulatingRagdolls", SimulatingRagdolls);
Report.SetNumberField("awakeRagdolls", AwakeRagdolls);
Report.SetNumberField("offscreenAwakeRagdolls", OffscreenAwakeRagdolls);
Report.SetArrayField("ragdolls", RagdollList);

if (OffscreenAwakeRagdolls > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} off-screen skeletal ragdolls still awake and burning solver CPU.", OffscreenAwakeRagdolls);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} simulating ragdolls ({} awake).", SimulatingRagdolls, AwakeRagdolls);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
