/**
 * @version v1
 * @summary Aggregates runtime collision profile usage across simulating versus non-simulating primitives to spot broadphase channel bloat.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:PhysicsRuntime
 *
 * audit-runtime-collision-profile-distribution
 */
/**
 * @begin audit-runtime-collision-profile-distribution
 * @summary Builds flat histogram counts of UPrimitiveComponent collision profiles split by simulating physics state across the active world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for collision profile distribution audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

TMap<FName, int32> SimulatingProfiles;
TMap<FName, int32> StaticProfiles;
int32 TotalPrimitives = 0;
int32 SimulatingPrimitives = 0;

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

		TotalPrimitives++;
		FName Profile = Prim.GetCollisionProfileName();
		if (Prim.IsSimulatingPhysics())
		{
			SimulatingPrimitives++;
			int32 Prev = 0;
			SimulatingProfiles.Find(Profile, Prev);
			SimulatingProfiles.Add(Profile, Prev + 1);
		}
		else
		{
			int32 Prev = 0;
			StaticProfiles.Find(Profile, Prev);
			StaticProfiles.Add(Profile, Prev + 1);
		}
	}
}

FJsonObject SimProfileJson;
for (auto Key, auto Value : SimulatingProfiles)
{
	SimProfileJson.SetNumberField(f"{Key}", Value);
}

FJsonObject StaticProfileJson;
for (auto Key, auto Value : StaticProfiles)
{
	StaticProfileJson.SetNumberField(f"{Key}", Value);
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("totalPrimitives", TotalPrimitives);
Report.SetNumberField("simulatingPrimitives", SimulatingPrimitives);
Report.SetObjectField("simulatingByProfile", SimProfileJson);
Report.SetObjectField("nonSimulatingByProfile", StaticProfileJson);

Log(f"Aggregated collision profiles for {TotalPrimitives} primitives ({SimulatingPrimitives} simulating).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
