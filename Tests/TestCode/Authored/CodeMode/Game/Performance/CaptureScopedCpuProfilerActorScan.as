/**
 * @version v1
 * @summary Instrument a multi-pass runtime actor and primitive census with Unreal Insights CPU profiler scopes to measure scan overhead.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Profiling
 *
 * capture-scoped-cpu-profiler-actor-scan
 */
/**
 * @begin capture-scoped-cpu-profiler-actor-scan
 * @summary Emits nested FCpuProfilerTraceScoped markers around actor enumeration and primitive component inspection while reporting world timing context.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for scoped CPU profiler actor scan.");
}

float64 StartWorldTime = World.GetTimeSeconds();
float32 CurrentDeltaSec = World.GetDeltaSeconds();
int32 ScannedActors = 0;
int32 ScannedPrimitives = 0;
int32 PhysicsSimulatedCount = 0;
int32 OverlapEnabledCount = 0;

{
	FCpuProfilerTraceScoped RootScope(FName("CodeMode_RuntimeActorAndPrimitiveCensus"));

	TArray<AActor> Actors;
	{
		FCpuProfilerTraceScoped EnumScope(FName("CodeMode_EnumerateAllActors"));
		GetAllActorsOfClass(Actors);
		ScannedActors = Actors.Num();
	}

	{
		FCpuProfilerTraceScoped PrimScope(FName("CodeMode_InspectPrimitiveComponents"));
		for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
		{
			AActor Actor = Actors[ActorIdx];
			if (Actor == nullptr)
			{
				continue;
			}

			TArray<UPrimitiveComponent> Prims;
			Actor.GetComponentsByClass(Prims);
			ScannedPrimitives += Prims.Num();

			for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
			{
				UPrimitiveComponent Prim = Prims[PrimIdx];
				if (Prim == nullptr)
				{
					continue;
				}

				if (Prim.IsSimulatingPhysics())
				{
					PhysicsSimulatedCount += 1;
				}
				if (Prim.GetGenerateOverlapEvents())
				{
					OverlapEnabledCount += 1;
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("worldTimeSeconds", StartWorldTime);
Report.SetNumberField("frameDeltaMs", CurrentDeltaSec * 1000.0f);
Report.SetNumberField("scannedActors", ScannedActors);
Report.SetNumberField("scannedPrimitives", ScannedPrimitives);
Report.SetNumberField("physicsSimulatedPrimitives", PhysicsSimulatedCount);
Report.SetNumberField("overlapEnabledPrimitives", OverlapEnabledCount);
Report.SetStringField("profilerScopeName", "CodeMode_RuntimeActorAndPrimitiveCensus");

UE_LOGFMT(LogAngelscript, Log, "Scoped CPU trace scan complete: {} actors, {} primitives, frame delta {} ms.", ScannedActors, ScannedPrimitives, CurrentDeltaSec * 1000.0f);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
