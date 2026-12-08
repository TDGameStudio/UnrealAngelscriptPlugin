/**
 * @version v1
 * @summary Detects invisible or hidden primitive components that retain active physics collision and create unintended invisible walls.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-hidden-primitive-collision
 */
/**
 * @begin check-hidden-primitive-collision
 * @summary Scans non-volume, non-trigger actors for hidden primitive components with QueryAndPhysics or PhysicsOnly collision enabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for invisible-wall collision audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 HiddenBlockingCount = 0;
FJsonArray InvisibleWalls;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Cast<AVolume>(Actor) != nullptr || Cast<ATriggerBase>(Actor) != nullptr)
	{
		continue;
	}

	bool bActorHidden = Actor.IsHidden();
	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);

	for (int32 PrimIdx = 0; PrimIdx < Primitives.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Primitives[PrimIdx];
		if (Prim == nullptr)
		{
			continue;
		}

		bool bCompInvisible = bActorHidden || !Prim.IsVisible();
		if (!bCompInvisible)
		{
			continue;
		}

		ECollisionEnabled CollMode = Prim.GetCollisionEnabled();
		bool bHasPhysicsBlock = CollMode == ECollisionEnabled::QueryAndPhysics || CollMode == ECollisionEnabled::PhysicsOnly;
		if (!bHasPhysicsBlock)
		{
			continue;
		}

		HiddenBlockingCount += 1;
		FJsonObject Wall;
		Wall.SetStringField("actor", Actor.GetActorNameOrLabel());
		Wall.SetStringField("component", FString::Format("{}", Prim.GetName()));
		Wall.SetStringField("collisionProfile", FString::Format("{}", Prim.GetCollisionProfileName()));
		Wall.SetBoolField("actorHidden", bActorHidden);
		Wall.SetBoolField("componentVisible", Prim.IsVisible());
		InvisibleWalls.AddObject(Wall);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("hiddenBlockingPrimitives", HiddenBlockingCount);
Report.SetArrayField("invisibleWalls", InvisibleWalls);

if (HiddenBlockingCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} hidden primitives with active physics collision.", HiddenBlockingCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No hidden physics-blocking primitives detected.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
