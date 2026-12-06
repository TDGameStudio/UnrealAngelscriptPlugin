/**
 * @version v1
 * @summary Detects hidden actors that still retain active physics or query collision, preventing accidental invisible walls.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-hidden-actors-still-blocking-collision
 */
/**
 * @begin detect-hidden-actors-still-blocking-collision
 * @summary Iterates all actors where IsHidden is true and flags primitive components whose CollisionEnabled mode is not NoCollision.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for hidden-actor collision audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 HiddenActorCount = 0;
int32 InvisibleColliderCount = 0;
FJsonArray InvisibleWalls;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !Actor.IsHidden())
	{
		continue;
	}

	HiddenActorCount += 1;
	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(Prims);
	for (int32 C = 0; C < Prims.Num(); ++C)
	{
		UPrimitiveComponent Prim = Prims[C];
		if (Prim == nullptr)
		{
			continue;
		}

		ECollisionEnabled Mode = Prim.GetCollisionEnabled();
		if (Mode != ECollisionEnabled::NoCollision)
		{
			InvisibleColliderCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Prim.GetName().ToString());
			Item.SetStringField("profile", Prim.GetCollisionProfileName().ToString());
			Item.SetBoolField("hasPhysics", Mode == ECollisionEnabled::PhysicsOnly || Mode == ECollisionEnabled::QueryAndPhysics);
			InvisibleWalls.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("hiddenActorsScanned", HiddenActorCount);
Report.SetNumberField("invisibleCollidersFound", InvisibleColliderCount);
Report.SetArrayField("invisibleWalls", InvisibleWalls);

if (InvisibleColliderCount > 0)
{
	Warning(f"Found {InvisibleColliderCount} hidden primitive components with active collision.");
}
Log(f"Scanned {HiddenActorCount} hidden actors; detected {InvisibleColliderCount} active invisible colliders.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
