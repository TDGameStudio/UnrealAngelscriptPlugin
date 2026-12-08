/**
 * @version v1
 * @summary Audits simulating primitive components that unnecessarily enable overlap event generation and cause broadphase overlap churn.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * check-overlap-events-on-sim-primitives
 */
/**
 * @begin check-overlap-events-on-sim-primitives
 * @summary Counts simulating primitives with GetGenerateOverlapEvents enabled and groups them by actor class to spotlight dynamic overlap overhead.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for simulating overlap event audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

TMap<FString, int32> CountsByClass;
int32 TotalSimulating = 0;
int32 OverlapEnabledSimulating = 0;
FJsonArray Samples;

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
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		TotalSimulating++;
		if (Prim.GetGenerateOverlapEvents())
		{
			OverlapEnabledSimulating++;
			FString ClassName = FString::Format("{}", Actor.GetClass().GetName());
			int32 Prev = 0;
			CountsByClass.Find(ClassName, Prev);
			CountsByClass.Add(ClassName, Prev + 1);

			if (Samples.Num() < 25)
			{
				FJsonObject Entry;
				Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
				Entry.SetStringField("class", ClassName);
				Entry.SetStringField("component", FString::Format("{}", Prim.GetName()));
				Entry.SetStringField("profile", FString::Format("{}", Prim.GetCollisionProfileName()));
				Samples.AddObject(Entry);
			}
		}
	}
}

FJsonObject ClassBreakdown;
TArray<FString> CountsByClassKeys;
CountsByClass.GetKeys(CountsByClassKeys);
for (int32 MapIdx = 0; MapIdx < CountsByClassKeys.Num(); ++MapIdx)
{
	FString Key = CountsByClassKeys[MapIdx];
	int32 Value = CountsByClass[Key];
	ClassBreakdown.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalSimulating", TotalSimulating);
Report.SetNumberField("overlapEnabledSimulating", OverlapEnabledSimulating);
Report.SetObjectField("byActorClass", ClassBreakdown);
Report.SetArrayField("samples", Samples);

UE_LOGFMT(LogAngelscript, Log, "Found {} of {} simulating primitives generating overlap events.", OverlapEnabledSimulating, TotalSimulating);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
