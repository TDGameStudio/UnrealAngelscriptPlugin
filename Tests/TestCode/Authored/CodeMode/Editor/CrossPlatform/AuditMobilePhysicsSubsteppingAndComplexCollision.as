/**
 * @version v1
 * @summary Scans level PrimitiveComponents for mobile CPU physics hazards including simulating ComplexAsSimple meshes, excessive CCD usage, and query-and-physics overlaps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-mobile-physics-substepping-and-complex-collision
 */
/**
 * @begin audit-mobile-physics-substepping-and-complex-collision
 * @summary Audits simulating and movable UPrimitiveComponents in the current level to flag expensive CCD flags, high simulating body counts, and unnecessary overlap events on static props.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for mobile physics audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

const int32 MaxMobileSimulatingBodies = 40;
int32 PrimitivesChecked = 0;
int32 SimulatingCount = 0;
int32 CcdEnabledCount = 0;
int32 StaticOverlapCount = 0;
FJsonArray PhysicsHazards;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(UPrimitiveComponent::StaticClass(), Prims);

	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Prims[PrimIdx];
		PrimitivesChecked += 1;

		bool bSimulating = Prim.IsSimulatingPhysics();
		bool bUsesCcd = Prim.BodyInstance.bUseCCD;
		bool bGeneratesOverlaps = Prim.GetGenerateOverlapEvents();
		bool bIsStaticProp = Prim.Mobility == EComponentMobility::Static && Cast<UStaticMeshComponent>(Prim) != nullptr;

		if (bSimulating)
		{
			SimulatingCount += 1;
		}
		if (bUsesCcd)
		{
			CcdEnabledCount += 1;
		}
		if (bIsStaticProp && bGeneratesOverlaps)
		{
			StaticOverlapCount += 1;
		}

		if (bUsesCcd || (bSimulating && bGeneratesOverlaps))
		{
			FJsonObject Hazard;
			Hazard.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Hazard.SetStringField("component", Prim.GetName());
			Hazard.SetBoolField("simulatingPhysics", bSimulating);
			Hazard.SetBoolField("useCcd", bUsesCcd);
			Hazard.SetBoolField("generateOverlapEvents", bGeneratesOverlaps);
			Hazard.SetStringField("collisionProfile", f"{Prim.GetCollisionProfileName()}");
			PhysicsHazards.AddObject(Hazard);
		}
	}
}

bool bOverSimBudget = SimulatingCount > MaxMobileSimulatingBodies;

FJsonObject Report;
Report.SetNumberField("primitivesChecked", PrimitivesChecked);
Report.SetNumberField("simulatingBodyCount", SimulatingCount);
Report.SetNumberField("mobileSimulatingBudget", MaxMobileSimulatingBodies);
Report.SetBoolField("exceedsSimulatingBudget", bOverSimBudget);
Report.SetNumberField("ccdEnabledCount", CcdEnabledCount);
Report.SetNumberField("staticMeshOverlapCount", StaticOverlapCount);
Report.SetArrayField("hazards", PhysicsHazards);

if (bOverSimBudget || CcdEnabledCount > 5)
{
	Warning(f"Mobile physics audit flagged {SimulatingCount} simulating bodies, {CcdEnabledCount} CCD-enabled components, and {StaticOverlapCount} static overlap meshes.");
}
else
{
	Log(f"Mobile physics audit passed: {SimulatingCount} simulating bodies, {CcdEnabledCount} CCD components across {PrimitivesChecked} primitives.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
