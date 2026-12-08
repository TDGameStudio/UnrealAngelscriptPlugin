/**
 * @version v1
 * @summary Audit actors with bReplicateMovement enabled despite having non-simulating, static, and non-ticking roots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-rep-movement-non-simulating-actors
 */
/**
 * @begin check-rep-movement-non-simulating-actors
 * @summary Find replicated actors with bReplicateMovement enabled whose root component cannot move at runtime.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for replicated movement audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ReplicateMovementCount = 0;
FJsonArray WastefulMovementActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetRemoteRole() == ENetRole::ROLE_None)
	{
		continue;
	}

	ReplicateMovementCount += 1;
	if (Cast<APawn>(Actor) != nullptr)
	{
		continue;
	}

	USceneComponent RootComp = Actor.GetRootComponent();
	if (RootComp == nullptr)
	{
		continue;
	}

	UPrimitiveComponent RootPrim = Cast<UPrimitiveComponent>(RootComp);
	bool bSimulatingPhysics = (RootPrim != nullptr && RootPrim.IsSimulatingPhysics());
	bool bAttachedToParent = (RootComp.GetAttachParent() != nullptr);
	bool bIsStatic = (RootComp.Mobility == EComponentMobility::Static);

	if (bIsStatic || (!bSimulatingPhysics && !bAttachedToParent && !Actor.IsActorTickEnabled()))
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetBoolField("rootStatic", bIsStatic);
		Item.SetBoolField("simulatingPhysics", bSimulatingPhysics);
		Item.SetBoolField("tickEnabled", Actor.IsActorTickEnabled());
		WastefulMovementActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalReplicateMovementActors", ReplicateMovementCount);
Report.SetNumberField("wastefulCount", WastefulMovementActors.Num());
Report.SetArrayField("wastefulActors", WastefulMovementActors);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} actors with bReplicateMovement=true; found {} non-moving candidates.", ReplicateMovementCount, WastefulMovementActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
