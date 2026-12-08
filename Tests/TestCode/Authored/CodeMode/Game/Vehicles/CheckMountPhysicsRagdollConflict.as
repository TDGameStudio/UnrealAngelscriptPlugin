/**
 * @version v1
 * @summary Detects conflicting physics simulation flags on mounted characters and their mount actors that cause tether impulses or ragdoll launches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:Physics
 *
 * check-mount-physics-ragdoll-conflict
 */
/**
 * @begin check-mount-physics-ragdoll-conflict
 * @summary Inspects attached rider capsules and skeletal meshes on vehicles or mounts to flag active SimulatePhysics or blocking pawn collision while seated.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for mount physics conflict audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 MountedRidersAudited = 0;
FJsonArray PhysicsConflicts;

for (int32 i = 0; i < Characters.Num(); ++i)
{
	ACharacter Rider = Characters[i];
	if (Rider == nullptr)
	{
		continue;
	}

	AActor Mount = Rider.GetAttachParentActor();
	if (Mount == nullptr)
	{
		continue;
	}

	MountedRidersAudited += 1;
	UCapsuleComponent Capsule = Cast<UCapsuleComponent>(Rider.GetRootComponent());
	TArray<USkeletalMeshComponent> Meshes;
	Rider.GetComponentsByClass(Meshes);
	USkeletalMeshComponent Mesh = (Meshes.Num() > 0) ? Meshes[0] : nullptr;

	bool bCapsuleSimulating = (Capsule != nullptr && Capsule.IsSimulatingPhysics());
	bool bMeshRagdollWhileSeated = (Mesh != nullptr && Mesh.IsSimulatingPhysics());
	bool bCapsuleBlockingMount = (Capsule != nullptr && Capsule.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics);

	if (bCapsuleSimulating || bMeshRagdollWhileSeated || bCapsuleBlockingMount)
	{
		FJsonObject Entry;
		Entry.SetStringField("rider", Rider.GetActorNameOrLabel());
		Entry.SetStringField("mount", Mount.GetActorNameOrLabel());
		Entry.SetBoolField("capsuleSimulatingPhysics", bCapsuleSimulating);
		Entry.SetBoolField("meshRagdollWhileSeated", bMeshRagdollWhileSeated);
		Entry.SetBoolField("capsuleQueryAndPhysicsWhileSeated", bCapsuleBlockingMount);
		PhysicsConflicts.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("mountedRidersAudited", MountedRidersAudited);
Report.SetNumberField("physicsConflictCount", PhysicsConflicts.Num());
Report.SetArrayField("physicsConflicts", PhysicsConflicts);

if (PhysicsConflicts.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mount physics conflict audit detected {} seated riders with conflicting simulation or capsule collision.", PhysicsConflicts.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mount physics and ragdoll conflict audit clean across {} mounted riders.", MountedRidersAudited);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
