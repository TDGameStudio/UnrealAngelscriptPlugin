/**
 * @version v1
 * @summary Deferred-spawns a ring of ambient prop actors with staggered tick intervals to prevent synchronized frame spikes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * spawn-deferred-props-with-custom-tick-intervals
 */
/**
 * @begin spawn-deferred-props-with-custom-tick-intervals
 * @summary Spawns eight ATargetPoint actors in a circle using deferred spawning, assigns staggered tick intervals before FinishSpawningActor, and reports their schedules.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available.");
}

int32 RingCount = 8;
float64 RadiusCm = 450.0;
FVector RingCenter(0.0, 0.0, 80.0);
FJsonArray PropsJson;

for (int32 Index = 0; Index < RingCount; ++Index)
{
	float64 AngleRad = (float64(Index) / float64(RingCount)) * 6.28318530718;
	FVector Pos = RingCenter + FVector(Math::Cos(AngleRad) * RadiusCm, Math::Sin(AngleRad) * RadiusCm, 0.0);
	FRotator Rot = (RingCenter - Pos).Rotation();
	FTransform Transform(Rot, Pos, FVector::OneVector);

	AActor Prop = Actor::SpawnActor(ATargetPoint::StaticClass(), Pos, Rot, NAME_None, true);
	if (Prop == nullptr)
	{
		continue;
	}

	float32 StaggeredInterval = 0.05 + (0.025 * float32(Index % 4));
	Prop.Tags.Add(n"StaggeredTickRing");
	Prop.SetActorTickEnabled(true);
	Prop.SetActorTickInterval(StaggeredInterval);
	Prop.FinishSpawningActor(Transform);

	FJsonObject Entry;
	Entry.SetStringField("actor", Prop.GetActorNameOrLabel());
	Entry.SetNumberField("ringIndex", Index);
	Entry.SetNumberField("tickIntervalSec", Prop.PrimaryActorTick.TickInterval);
	PropsJson.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("ringCount", PropsJson.Num());
Report.SetNumberField("radiusCm", RadiusCm);
Report.SetArrayField("props", PropsJson);

Log(f"Deferred-spawned {PropsJson.Num()} staggered-tick ring props in {World.GetName()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
