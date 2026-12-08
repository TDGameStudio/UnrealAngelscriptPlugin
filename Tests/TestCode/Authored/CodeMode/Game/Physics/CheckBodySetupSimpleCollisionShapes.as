/**
 * @version v1
 * @summary Detects active physics-colliding components whose UBodySetup::AggGeom contains zero simple collision shapes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * check-body-setup-simple-collision-shapes
 */
/**
 * @begin check-body-setup-simple-collision-shapes
 * @summary Checks UBodySetup::AggGeom element counts on QueryAndPhysics and PhysicsOnly components that do not use Complex-As-Simple.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for missing simple collision shape audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 CheckedComponents = 0;
int32 EmptyGeomCount = 0;
FJsonArray MissingShapes;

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
		if (Prim == nullptr)
		{
			continue;
		}

		ECollisionEnabled Mode = Prim.GetCollisionEnabled();
		if (Mode != ECollisionEnabled::PhysicsOnly && Mode != ECollisionEnabled::QueryAndPhysics)
		{
			continue;
		}

		UBodySetup Setup = Prim.GetBodySetup();
		if (Setup == nullptr || Setup.CollisionTraceFlag == ECollisionTraceFlag::CTF_UseComplexAsSimple)
		{
			continue;
		}

		CheckedComponents++;
		int32 SimpleCount = Setup.AggGeom.GetElementCount();
		if (SimpleCount == 0)
		{
			EmptyGeomCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetBoolField("simulatingPhysics", Prim.IsSimulatingPhysics());
			Item.SetStringField("profile", FString::Format("{}", Prim.GetCollisionProfileName()));
			MissingShapes.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("checkedPhysicsComponents", CheckedComponents);
Report.SetNumberField("emptyAggGeomCount", EmptyGeomCount);
Report.SetArrayField("missingShapes", MissingShapes);

if (EmptyGeomCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} physics-enabled components with zero simple shapes in UBodySetup::AggGeom.", EmptyGeomCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} physics-enabled components have valid simple collision geometry.", CheckedComponents);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
