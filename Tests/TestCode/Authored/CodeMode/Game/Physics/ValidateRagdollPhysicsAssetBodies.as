/**
 * @version v1
 * @summary Compares runtime USkeletalMeshComponent::Bodies against assigned UPhysicsAsset body setups to catch missing or invalid bone bodies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * validate-ragdoll-physics-asset-bodies
 */
/**
 * @begin validate-ragdoll-physics-asset-bodies
 * @summary Verifies that every simulating skeletal mesh component has an initialized FBodyInstance for each UPhysicsAsset SkeletalBodySetup entry.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for PhysicsAsset body coverage audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedSkelMeshes = 0;
int32 MismatchCount = 0;
FJsonArray Mismatches;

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
		if (Skel == nullptr || Skel.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			continue;
		}

		AuditedSkelMeshes++;
		UPhysicsAsset PhysAsset = Skel.GetPhysicsAsset();
		if (PhysAsset == nullptr)
		{
			MismatchCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetStringField("issue", "MissingPhysicsAsset");
			Mismatches.AddObject(Item);
			continue;
		}

		int32 ExpectedBodies = PhysAsset.SkeletalBodySetups.Num();
		int32 ActualBodies = Skel.Bodies.Num();
		int32 InvalidHandles = 0;
		for (int32 BIdx = 0; BIdx < ActualBodies; ++BIdx)
		{
			FBodyInstance Body = Skel.Bodies[BIdx];
			if (Body == nullptr || !Body.IsValidBodyInstance())
			{
				InvalidHandles++;
			}
		}

		if (ActualBodies != ExpectedBodies || InvalidHandles > 0)
		{
			MismatchCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetStringField("physicsAsset", FString::Format("{}", PhysAsset.GetName()));
			Item.SetNumberField("expectedBodies", ExpectedBodies);
			Item.SetNumberField("actualBodies", ActualBodies);
			Item.SetNumberField("invalidBodyHandles", InvalidHandles);
			Mismatches.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedSkeletalMeshes", AuditedSkelMeshes);
Report.SetNumberField("mismatchCount", MismatchCount);
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "PhysicsAsset coverage audit checked {} skeletal meshes and found {} mismatches.", AuditedSkelMeshes, MismatchCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
